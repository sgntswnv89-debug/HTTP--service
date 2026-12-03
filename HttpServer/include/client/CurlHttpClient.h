#pragma once

#include "HttpClient.h"

namespace http
{
namespace client
{

class CurlHttpClient : public HttpClient
{
public:
    HttpClientResponse send(const HttpClientRequest& request) const override;
};

} // namespace client
} // namespace http
