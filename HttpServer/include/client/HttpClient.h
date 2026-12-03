#pragma once

#include "HttpClientRequest.h"
#include "HttpClientResponse.h"

namespace http
{
namespace client
{

class HttpClient
{
public:
    virtual ~HttpClient() = default;
    virtual HttpClientResponse send(const HttpClientRequest& request) const = 0;
};

} // namespace client
} // namespace http
