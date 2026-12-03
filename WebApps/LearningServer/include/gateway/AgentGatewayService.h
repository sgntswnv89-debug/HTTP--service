#pragma once

#include "agent/AgentServiceClient.h"

#include <atomic>
#include <memory>

namespace learning
{
namespace gateway
{

struct AgentGatewayResponse
{
    agent::AgentRunResponse result;
    long latencyMs = 0;
};

class AgentGatewayService
{
public:
    AgentGatewayService(std::shared_ptr<agent::AgentServiceClient> agentClient,
                        int maxConcurrentRequests);

    AgentGatewayResponse run(const agent::AgentRunRequest& request) const;
    bool health() const noexcept;

private:
    std::shared_ptr<agent::AgentServiceClient> agentClient_;
    int maxConcurrentRequests_;
    mutable std::atomic<int> activeRequests_ {0};
};

} // namespace gateway
} // namespace learning
