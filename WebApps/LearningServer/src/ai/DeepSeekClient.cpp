#include "ai/DeepSeekClient.h"

#include "client/HttpClientException.h"

#include <nlohmann/json.hpp>

#include <utility>

namespace learning
{
namespace ai
{

DeepSeekClient::DeepSeekClient(DeepSeekConfig config,
                               std::shared_ptr<http::client::HttpClient> httpClient)
    : config_(std::move(config)), httpClient_(std::move(httpClient))
{
    while (!config_.baseUrl.empty() && config_.baseUrl.back() == '/')
    {
        config_.baseUrl.pop_back();
    }
}

ChatCompletion DeepSeekClient::chat(const std::vector<ChatMessage>& messages) const
{
    if (messages.empty())
    {
        throw LLMException(LLMError::Unknown,
                           "At least one chat message is required");
    }

    nlohmann::json payload;
    payload["model"] = config_.model;
    payload["stream"] = false;
    payload["messages"] = nlohmann::json::array();
    for (const auto& message : messages)
    {
        payload["messages"].push_back({
            {"role", message.role},
            {"content", message.content}
        });
    }

    http::client::HttpClientRequest request;
    request.url = config_.baseUrl + "/chat/completions";
    request.method = "POST";
    request.headers["Content-Type"] = "application/json";
    request.headers["Authorization"] = "Bearer " + config_.apiKey;
    request.body = payload.dump();
    request.connectTimeoutMs = config_.connectTimeoutMs;
    request.requestTimeoutMs = config_.requestTimeoutMs;

    http::client::HttpClientResponse upstream;
    try
    {
        upstream = httpClient_->send(request);
    }
    catch (const http::client::HttpClientException& error)
    {
        if (error.error() == http::client::HttpClientError::Timeout)
        {
            throw LLMException(LLMError::Timeout, "Model service timed out");
        }
        throw LLMException(LLMError::Unavailable, "Model service is unavailable");
    }

    nlohmann::json response;
    try
    {
        response = nlohmann::json::parse(upstream.body);
    }
    catch (const nlohmann::json::exception&)
    {
        throw LLMException(LLMError::InvalidResponse,
                           "Model service returned invalid JSON");
    }

    if (upstream.statusCode < 200 || upstream.statusCode >= 300)
    {
        std::string message = "Model service rejected the request";
        if (response.contains("error") && response["error"].is_object())
        {
            message = response["error"].value("message", message);
        }

        if (upstream.statusCode == 401 || upstream.statusCode == 403)
        {
            throw LLMException(LLMError::Authentication, message);
        }
        if (upstream.statusCode == 429)
        {
            throw LLMException(LLMError::RateLimited, message);
        }
        throw LLMException(LLMError::Unavailable, message);
    }

    try
    {
        return {
            response.value("id", ""),
            response.value("model", config_.model),
            response.at("choices").at(0).at("message").at("content").get<std::string>()
        };
    }
    catch (const nlohmann::json::exception&)
    {
        throw LLMException(LLMError::InvalidResponse,
                           "Model response does not contain assistant content");
    }
}

} // namespace ai
} // namespace learning
