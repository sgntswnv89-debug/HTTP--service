#include "gateway/AgentGatewayService.h"

#include <chrono>
#include <utility>

namespace learning
{
namespace gateway
{

AgentGatewayService::AgentGatewayService(
    std::shared_ptr<agent::AgentServiceClient> agentClient,
    int maxConcurrentRequests)
    : agentClient_(std::move(agentClient)),
      maxConcurrentRequests_(maxConcurrentRequests)
{
}

AgentGatewayResponse AgentGatewayService::run(
    const agent::AgentRunRequest& request) const
{
    int active = activeRequests_.load();
    do
    {
        if (active >= maxConcurrentRequests_)
        {
            throw agent::AgentServiceException(
                agent::AgentServiceError::Busy,
                "Agent gateway is at capacity");
        }
    } while (!activeRequests_.compare_exchange_weak(active, active + 1));

    struct RequestGuard
    {
        std::atomic<int>& counter;
        ~RequestGuard() { counter.fetch_sub(1); }
    } guard {activeRequests_};

    const auto started = std::chrono::steady_clock::now();
    agent::AgentRunResponse result = agentClient_->run(request);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started);
    return {std::move(result), elapsed.count()};
}

bool AgentGatewayService::health() const noexcept
{
    return agentClient_->health();
}

} // namespace gateway
} // namespace learning
