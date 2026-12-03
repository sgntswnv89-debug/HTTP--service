#include "gateway/AIGatewayService.h"

#include <chrono>
#include <utility>

namespace learning
{
namespace gateway
{

AIGatewayService::AIGatewayService(std::shared_ptr<ai::LLMClient> llmClient,
                                   int maxConcurrentRequests)
    : llmClient_(std::move(llmClient)),
      maxConcurrentRequests_(maxConcurrentRequests)
{
}

GatewayChatResponse AIGatewayService::chat(const GatewayChatRequest& request) const
{
    int active = activeRequests_.load();
    do
    {
        if (active >= maxConcurrentRequests_)
        {
            throw GatewayException(GatewayError::Busy,
                                   "AI gateway is at capacity");
        }
    } while (!activeRequests_.compare_exchange_weak(active, active + 1));

    struct RequestGuard
    {
        std::atomic<int>& counter;
        ~RequestGuard() { counter.fetch_sub(1); }
    } guard {activeRequests_};

    const auto started = std::chrono::steady_clock::now();
    try
    {
        const ai::ChatCompletion completion = llmClient_->chat(request.messages);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started);
        return {
            request.requestId,
            completion.id,
            llmClient_->provider(),
            completion.model,
            completion.content,
            elapsed.count()
        };
    }
    catch (const ai::LLMException& error)
    {
        switch (error.error())
        {
            case ai::LLMError::Authentication:
                throw GatewayException(GatewayError::Authentication, error.what());
            case ai::LLMError::RateLimited:
                throw GatewayException(GatewayError::RateLimited, error.what());
            case ai::LLMError::Timeout:
                throw GatewayException(GatewayError::Timeout, error.what());
            case ai::LLMError::Unavailable:
                throw GatewayException(GatewayError::Unavailable, error.what());
            case ai::LLMError::InvalidResponse:
                throw GatewayException(GatewayError::InvalidResponse, error.what());
            default:
                throw GatewayException(GatewayError::Internal, "AI gateway request failed");
        }
    }
}

} // namespace gateway
} // namespace learning
