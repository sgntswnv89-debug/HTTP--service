#pragma once

#include "agent/AgentServiceTypes.h"
#include "client/HttpClient.h"

#include <memory>
#include <string>

namespace learning
{
namespace agent
{

class AgentServiceClient
{
public:
    AgentServiceClient(AgentServiceConfig config,
                       std::shared_ptr<http::client::HttpClient> httpClient);

    AgentRunResponse run(const AgentRunRequest& request) const;
    bool health() const noexcept;

private:
    AgentServiceConfig config_;
    std::shared_ptr<http::client::HttpClient> httpClient_;
};

} // namespace agent
} // namespace learning
