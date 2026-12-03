#include "handlers/AgentHandler.h"

#include <muduo/base/Logging.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <cctype>
#include <chrono>
#include <sstream>
#include <string>
#include <utility>

namespace
{

std::string createRequestId()
{
    static std::atomic<unsigned long> sequence {0};
    const auto now = std::chrono::system_clock::now().time_since_epoch().count();
    std::ostringstream value;
    value << std::hex << now << '-' << sequence.fetch_add(1);
    return value.str();
}

bool isRequestIdValid(const std::string& value)
{
    if (value.empty() || value.size() > 128)
    {
        return false;
    }
    for (unsigned char character : value)
    {
        if (!std::isalnum(character) && character != '-' &&
            character != '_' && character != '.')
        {
            return false;
        }
    }
    return true;
}

void writeJsonResponse(const http::HttpRequest& req,
                       http::HttpResponse* resp,
                       http::HttpResponse::HttpStatusCode status,
                       const std::string& statusMessage,
                       const std::string& requestId,
                       const nlohmann::json& body)
{
    const std::string serialized = body.dump();
    resp->setStatusLine(req.getVersion(), status, statusMessage);
    resp->setContentType("application/json; charset=utf-8");
    resp->setContentLength(serialized.size());
    resp->setBody(serialized);
    resp->addHeader("X-Request-ID", requestId);
    resp->setCloseConnection(false);
}

struct ErrorResponse
{
    http::HttpResponse::HttpStatusCode status;
    const char* statusMessage;
    const char* code;
};

ErrorResponse mapAgentError(learning::agent::AgentServiceError error)
{
    using Error = learning::agent::AgentServiceError;
    switch (error)
    {
        case Error::Busy:
            return {http::HttpResponse::k503ServiceUnavailable,
                    "Service Unavailable", "AGENT_GATEWAY_BUSY"};
        case Error::Authentication:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "AGENT_SERVICE_AUTH_FAILED"};
        case Error::Timeout:
            return {http::HttpResponse::k504GatewayTimeout,
                    "Gateway Timeout", "AGENT_SERVICE_TIMEOUT"};
        case Error::Unavailable:
            return {http::HttpResponse::k503ServiceUnavailable,
                    "Service Unavailable", "AGENT_SERVICE_UNAVAILABLE"};
        case Error::InvalidResponse:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "INVALID_AGENT_RESPONSE"};
        default:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "AGENT_EXECUTION_FAILED"};
    }
}

} // namespace

namespace learning
{

AgentHandler::AgentHandler(std::shared_ptr<gateway::AgentGatewayService> gateway)
    : gateway_(std::move(gateway))
{
}

void AgentHandler::handle(const http::HttpRequest& req, http::HttpResponse* resp)
{
    std::string requestId = req.getHeader("X-Request-ID");
    if (!isRequestIdValid(requestId))
    {
        requestId = createRequestId();
    }

    nlohmann::json body;
    try
    {
        body = nlohmann::json::parse(req.getBody());
    }
    catch (const nlohmann::json::exception&)
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_JSON"},
                                      {"message", "Request body must be valid JSON"}}}});
        return;
    }

    if (!body.is_object() || !body.contains("message") ||
        !body["message"].is_string() || body["message"].get<std::string>().empty())
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_REQUEST"},
                                      {"message", "Field 'message' must be a non-empty string"}}}});
        return;
    }
    if (body["message"].get<std::string>().size() > 20000)
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_REQUEST"},
                                      {"message", "Field 'message' exceeds 20000 bytes"}}}});
        return;
    }

    if (body.contains("learner_level") && !body["learner_level"].is_string())
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_REQUEST"},
                                      {"message", "Field 'learner_level' must be a string"}}}});
        return;
    }
    const std::string learnerLevel = body.value("learner_level", "beginner");
    if (learnerLevel.empty())
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_REQUEST"},
                                      {"message", "Field 'learner_level' must not be empty"}}}});
        return;
    }
    if (learnerLevel.size() > 64)
    {
        writeJsonResponse(req, resp, http::HttpResponse::k400BadRequest,
                          "Bad Request", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INVALID_REQUEST"},
                                      {"message", "Field 'learner_level' exceeds 64 bytes"}}}});
        return;
    }

    try
    {
        const agent::AgentRunRequest gatewayRequest {
            requestId, body["message"].get<std::string>(), learnerLevel};
        const auto response = gateway_->run(gatewayRequest);
        writeJsonResponse(req, resp, http::HttpResponse::k200Ok, "OK", requestId,
                          {{"request_id", response.result.requestId},
                           {"run_id", response.result.runId},
                           {"agent", response.result.agent},
                           {"message", response.result.message},
                           {"latency_ms", response.latencyMs}});
        LOG_INFO << "request_id=" << requestId
                 << " path=/api/agent/run agent=" << response.result.agent
                 << " run_id=" << response.result.runId
                 << " latency_ms=" << response.latencyMs << " status=200";
    }
    catch (const agent::AgentServiceException& error)
    {
        const ErrorResponse mapped = mapAgentError(error.error());
        writeJsonResponse(req, resp, mapped.status, mapped.statusMessage, requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", mapped.code},
                                      {"message", error.what()}}}});
        LOG_WARN << "request_id=" << requestId
                 << " path=/api/agent/run error=" << mapped.code;
    }
    catch (const std::exception&)
    {
        writeJsonResponse(req, resp, http::HttpResponse::k500InternalServerError,
                          "Internal Server Error", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INTERNAL_ERROR"},
                                      {"message", "Internal server error"}}}});
        LOG_ERROR << "request_id=" << requestId
                  << " path=/api/agent/run error=INTERNAL_ERROR";
    }
}

} // namespace learning
