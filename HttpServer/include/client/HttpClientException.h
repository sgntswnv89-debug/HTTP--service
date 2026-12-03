#pragma once

#include <stdexcept>
#include <string>

namespace http
{
namespace client
{

enum class HttpClientError
{
    Timeout,
    Connection,
    Transport
};

class HttpClientException : public std::runtime_error
{
public:
    HttpClientException(HttpClientError error, const std::string& message)
        : std::runtime_error(message), error_(error)
    {
    }

    HttpClientError error() const noexcept { return error_; }

private:
    HttpClientError error_;
};

} // namespace client
} // namespace http