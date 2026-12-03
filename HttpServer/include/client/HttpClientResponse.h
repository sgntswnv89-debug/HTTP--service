#pragma once

#include <map>
#include <string>

namespace http
{
namespace client
{

struct HttpClientResponse
{
    long statusCode = 0;
    std::map<std::string, std::string> headers;
    std::string body;
};

} // namespace client
} // namespace http
