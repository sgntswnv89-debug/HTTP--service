#include "agent/AgentServiceClient.h"

#include "client/HttpClientException.h"
#include <nlohmann/json.hpp>

#include <utility>

namespace
{

std::string requiredString(const nlohmann::json& body, const char* field)
{
    if (!body.contains(field) || !body[field].is_string() ||
        body[field].get<std::string>().empty())
    {
        throw learning::agent::AgentServiceException(
            learning::agent::AgentServiceError::InvalidResponse,
            std::string("Agent response is missing field '") + field + "'");
    }
    return body[field].get<std::string>();
}

std::string upstreamMessage(const nlohmann::json& body,
                            const std::string& fallback)
{
    if (body.contains("error") && body["error"].is_object() &&
        body["error"].contains("message") && body["error"]["message"].is_string())
    {
        return body["error"]["message"].get<std::string>();
    }
    return fallback;
}

} // namespace

namespace learning
{
namespace agent
{

AgentServiceClient::AgentServiceClient(
    AgentServiceConfig config,
    std::shared_ptr<http::client::HttpClient> httpClient)
    : config_(std::move(config)), httpClient_(std::move(httpClient))
{
    while (!config_.baseUrl.empty() && config_.baseUrl.back() == '/')
    {
        config_.baseUrl.pop_back();
    }
}

AgentRunResponse AgentServiceClient::run(const AgentRunRequest& request) const
{
    http::client::HttpClientRequest httpRequest;
    httpRequest.method = "POST";
    httpRequest.url = config_.baseUrl + "/internal/agent/run";
    httpRequest.headers["Content-Type"] = "application/json";
    httpRequest.headers["X-Request-ID"] = request.requestId;
    httpRequest.headers["X-Internal-Token"] = config_.internalToken;
    httpRequest.body = nlohmann::json({
        {"request_id", request.requestId},
        {"message", request.message},
        {"learner_level", request.learnerLevel}
    }).dump();
    httpRequest.connectTimeoutMs = config_.connectTimeoutMs;
    httpRequest.requestTimeoutMs = config_.requestTimeoutMs;

    http::client::HttpClientResponse httpResponse;
    try
    {
        httpResponse = httpClient_->send(httpRequest);
    }
    catch (const http::client::HttpClientException& error)
    {
        if (error.error() == http::client::HttpClientError::Timeout)
        {
            throw AgentServiceException(AgentServiceError::Timeout, error.what());
        }
        throw AgentServiceException(AgentServiceError::Unavailable, error.what());
    }

    nlohmann::json body;
    try
    {
        body = nlohmann::json::parse(httpResponse.body);
    }
    catch (const nlohmann::json::exception&)
    {
        throw AgentServiceException(AgentServiceError::InvalidResponse,
                                    "Agent service returned invalid JSON");
    }

    if (httpResponse.statusCode == 401 || httpResponse.statusCode == 403)
    {
        throw AgentServiceException(
            AgentServiceError::Authentication,
            upstreamMessage(body, "Agent service authentication failed"));
    }
    if (httpResponse.statusCode < 200 || httpResponse.statusCode >= 300)
    {
        throw AgentServiceException(
            httpResponse.statusCode >= 500 ? AgentServiceError::ExecutionFailed
                                           : AgentServiceError::Unavailable,
            upstreamMessage(body, "Agent service request failed"));
    }

    return {requiredString(body, "request_id"),
            requiredString(body, "run_id"),
            requiredString(body, "agent"),
            requiredString(body, "message")};
}

bool AgentServiceClient::health() const noexcept
{
    try
    {
        http::client::HttpClientRequest request;
        request.method = "GET";
        request.url = config_.baseUrl + "/internal/health";
        request.connectTimeoutMs = config_.connectTimeoutMs;
        request.requestTimeoutMs = config_.connectTimeoutMs;
        const auto response = httpClient_->send(request);
        if (response.statusCode < 200 || response.statusCode >= 300)
        {
            return false;
        }
        const auto body = nlohmann::json::parse(response.body);
        return body.value("status", "") == "ok";
    }
    catch (const std::exception&)
    {
        return false;
    }
}

} // namespace agent
} // namespace learning
