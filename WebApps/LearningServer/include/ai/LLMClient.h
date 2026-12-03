#pragma once

#include <string>
#include <stdexcept>
#include <vector>

namespace learning
{
namespace ai
{

struct ChatMessage
{
    std::string role;
    std::string content;
};

struct ChatCompletion
{
    std::string id;
    std::string model;
    std::string content;
};

enum class LLMError
{
    Authentication,
    RateLimited,
    Timeout,
    Unavailable,
    InvalidResponse,
    Unknown
};

class LLMException : public std::runtime_error
{
public:
    LLMException(LLMError error, const std::string& message)
        : std::runtime_error(message), error_(error)
    {
    }

    LLMError error() const noexcept { return error_; }

private:
    LLMError error_;
};

class LLMClient
{
public:
    virtual ~LLMClient() = default;
    virtual ChatCompletion chat(const std::vector<ChatMessage>& messages) const = 0;
    virtual std::string provider() const = 0;
};

} // namespace ai
} // namespace learning