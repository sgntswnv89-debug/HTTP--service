#pragma once

#include "ai/LLMClient.h"

#include <atomic>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace learning
{
namespace gateway
{

enum class GatewayError
{
    Busy,
    Authentication,
    RateLimited,
    Timeout,
    Unavailable,
    InvalidResponse,
    Internal
};

class GatewayException : public std::runtime_error
{
public:
    GatewayException(GatewayError error, const std::string& message)
        : std::runtime_error(message), error_(error)
    {
    }

    GatewayError error() const noexcept { return error_; }

private:
    GatewayError error_;
};

struct GatewayChatRequest
{
    std::string requestId;
    std::vector<ai::ChatMessage> messages;
};

struct GatewayChatResponse
{
    std::string requestId;
    std::string completionId;
    std::string provider;
    std::string model;
    std::string content;
    long latencyMs = 0;
};

class AIGatewayService
{
public:
    AIGatewayService(std::shared_ptr<ai::LLMClient> llmClient,
                     int maxConcurrentRequests);

    GatewayChatResponse chat(const GatewayChatRequest& request) const;

private:
    std::shared_ptr<ai::LLMClient> llmClient_;
    int maxConcurrentRequests_;
    mutable std::atomic<int> activeRequests_ {0};
};

} // namespace gateway
} // namespace learning
