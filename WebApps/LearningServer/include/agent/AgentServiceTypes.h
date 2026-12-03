#pragma once

#include <stdexcept>
#include <string>

namespace learning
{
namespace agent
{

struct AgentServiceConfig
{
    std::string baseUrl = "http://127.0.0.1:8000";
    std::string internalToken;
    long connectTimeoutMs = 1000;
    long requestTimeoutMs = 60000;
};

struct AgentRunRequest
{
    std::string requestId;
    std::string message;
    std::string learnerLevel = "beginner";
};

struct AgentRunResponse
{
    std::string requestId;
    std::string runId;
    std::string agent;
    std::string message;
};

enum class AgentServiceError
{
    Busy,
    Authentication,
    Timeout,
    Unavailable,
    InvalidResponse,
    ExecutionFailed
};

class AgentServiceException : public std::runtime_error
{
public:
    AgentServiceException(AgentServiceError error, const std::string& message)
        : std::runtime_error(message), error_(error)
    {
    }

    AgentServiceError error() const noexcept { return error_; }

private:
    AgentServiceError error_;
};

} // namespace agent
} // namespace learning
