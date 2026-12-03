#pragma once

#include <map>
#include <string>

namespace http
{
namespace client
{

struct HttpClientRequest
{
    std::string url;
    std::string method = "GET";
    std::map<std::string, std::string> headers;
    std::string body;
    long connectTimeoutMs = 3000;
    long requestTimeoutMs = 60000;
};

} // namespace client
} // namespace http
