#include "client/CurlHttpClient.h"

#include "client/HttpClientException.h"

#include <curl/curl.h>

#include <memory>
#include <string>

namespace
{

size_t writeBody(char* data, size_t size, size_t count, void* userData)
{
    const size_t bytes = size * count;
    static_cast<std::string*>(userData)->append(data, bytes);
    return bytes;
}

size_t writeHeader(char* data, size_t size, size_t count, void* userData)
{
    const size_t bytes = size * count;
    const std::string line(data, bytes);
    const size_t colon = line.find(':');
    if (colon != std::string::npos)
    {
        size_t valueStart = colon + 1;
        while (valueStart < line.size() && line[valueStart] == ' ')
        {
            ++valueStart;
        }
        size_t valueEnd = line.find_last_not_of("\r\n");
        if (valueEnd != std::string::npos && valueEnd >= valueStart)
        {
            auto* response = static_cast<http::client::HttpClientResponse*>(userData);
            response->headers[line.substr(0, colon)] =
                line.substr(valueStart, valueEnd - valueStart + 1);
        }
    }
    return bytes;
}

struct CurlHandleDeleter
{
    void operator()(CURL* handle) const { curl_easy_cleanup(handle); }
};

struct CurlHeadersDeleter
{
    void operator()(curl_slist* headers) const { curl_slist_free_all(headers); }
};

void ensureCurlInitialized()
{
    static const CURLcode initialized = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (initialized != CURLE_OK)
    {
        throw http::client::HttpClientException(
            http::client::HttpClientError::Transport,
            "Failed to initialize HTTP client");
    }
}

} // namespace

namespace http
{
namespace client
{

HttpClientResponse CurlHttpClient::send(const HttpClientRequest& request) const
{
    ensureCurlInitialized();
    std::unique_ptr<CURL, CurlHandleDeleter> curl(curl_easy_init());
    if (!curl)
    {
        throw HttpClientException(HttpClientError::Transport,
                                  "Failed to create HTTP client");
    }

    curl_slist* rawHeaders = nullptr;
    for (const auto& header : request.headers)
    {
        const std::string value = header.first + ": " + header.second;
        rawHeaders = curl_slist_append(rawHeaders, value.c_str());
    }
    std::unique_ptr<curl_slist, CurlHeadersDeleter> headers(rawHeaders);

    HttpClientResponse response;
    curl_easy_setopt(curl.get(), CURLOPT_URL, request.url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_CUSTOMREQUEST, request.method.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
    if (!request.body.empty())
    {
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, request.body.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE,
                         static_cast<long>(request.body.size()));
    }
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, writeBody);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response.body);
    curl_easy_setopt(curl.get(), CURLOPT_HEADERFUNCTION, writeHeader);
    curl_easy_setopt(curl.get(), CURLOPT_HEADERDATA, &response);
    curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT_MS, request.connectTimeoutMs);
    curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT_MS, request.requestTimeoutMs);
    curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L);

    const CURLcode result = curl_easy_perform(curl.get());
    if (result != CURLE_OK)
    {
        const HttpClientError error = result == CURLE_OPERATION_TIMEDOUT
            ? HttpClientError::Timeout
            : (result == CURLE_COULDNT_CONNECT || result == CURLE_COULDNT_RESOLVE_HOST)
                ? HttpClientError::Connection
                : HttpClientError::Transport;
        throw HttpClientException(error, curl_easy_strerror(result));
    }

    curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &response.statusCode);
    return response;
}

} // namespace client
} // namespace http