#pragma once

#include <memory>
#include <string>

#include "LLMClient.h"
#include "client/HttpClient.h"

namespace learning
{
namespace ai
{

struct DeepSeekConfig
{
    std::string apiKey;
    std::string baseUrl = "https://api.deepseek.com";
    std::string model = "deepseek-v4-flash";
    long connectTimeoutMs = 3000;
    long requestTimeoutMs = 60000;
};

class DeepSeekClient : public LLMClient
{
public:
    DeepSeekClient(DeepSeekConfig config,
                   std::shared_ptr<http::client::HttpClient> httpClient);

    ChatCompletion chat(const std::vector<ChatMessage>& messages) const override;
    std::string provider() const override { return "deepseek"; }

private:
    DeepSeekConfig config_;
    std::shared_ptr<http::client::HttpClient> httpClient_;
};

} // namespace ai
} // namespace learning