#include "handlers/ChatHandler.h"

#include <muduo/base/Logging.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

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

ErrorResponse mapGatewayError(learning::gateway::GatewayError error)
{
    using Error = learning::gateway::GatewayError;
    switch (error)
    {
        case Error::Busy:
            return {http::HttpResponse::k503ServiceUnavailable,
                    "Service Unavailable", "GATEWAY_BUSY"};
        case Error::Authentication:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "MODEL_AUTH_FAILED"};
        case Error::RateLimited:
            return {http::HttpResponse::k503ServiceUnavailable,
                    "Service Unavailable", "MODEL_RATE_LIMITED"};
        case Error::Timeout:
            return {http::HttpResponse::k504GatewayTimeout,
                    "Gateway Timeout", "UPSTREAM_TIMEOUT"};
        case Error::Unavailable:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "UPSTREAM_UNAVAILABLE"};
        case Error::InvalidResponse:
            return {http::HttpResponse::k502BadGateway,
                    "Bad Gateway", "INVALID_UPSTREAM_RESPONSE"};
        default:
            return {http::HttpResponse::k500InternalServerError,
                    "Internal Server Error", "INTERNAL_ERROR"};
    }
}

} // namespace

namespace learning
{

ChatHandler::ChatHandler(std::shared_ptr<gateway::AIGatewayService> gateway)
    : gateway_(std::move(gateway))
{
}

void ChatHandler::handle(const http::HttpRequest& req, http::HttpResponse* resp)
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

    std::vector<ai::ChatMessage> messages;
    if (body.contains("system_prompt") && body["system_prompt"].is_string() &&
        !body["system_prompt"].get<std::string>().empty())
    {
        messages.push_back({"system", body["system_prompt"].get<std::string>()});
    }
    messages.push_back({"user", body["message"].get<std::string>()});

    try
    {
        gateway::GatewayChatRequest gatewayRequest {requestId, std::move(messages)};
        const gateway::GatewayChatResponse result = gateway_->chat(gatewayRequest);
        writeJsonResponse(req, resp, http::HttpResponse::k200Ok, "OK", requestId,
                          {{"request_id", result.requestId},
                           {"id", result.completionId},
                           {"provider", result.provider},
                           {"model", result.model},
                           {"message", result.content},
                           {"latency_ms", result.latencyMs}});
        LOG_INFO << "request_id=" << requestId
                 << " path=/api/chat provider=" << result.provider
                 << " latency_ms=" << result.latencyMs << " status=200";
    }
    catch (const gateway::GatewayException& error)
    {
        const ErrorResponse mapped = mapGatewayError(error.error());
        writeJsonResponse(req, resp, mapped.status, mapped.statusMessage, requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", mapped.code},
                                      {"message", error.what()}}}});
        LOG_WARN << "request_id=" << requestId
                 << " path=/api/chat error=" << mapped.code;
    }
    catch (const std::exception&)
    {
        writeJsonResponse(req, resp, http::HttpResponse::k500InternalServerError,
                          "Internal Server Error", requestId,
                          {{"request_id", requestId},
                           {"error", {{"code", "INTERNAL_ERROR"},
                                      {"message", "Internal server error"}}}});
        LOG_ERROR << "request_id=" << requestId
                  << " path=/api/chat error=INTERNAL_ERROR";
    }
}

} // namespace learning
