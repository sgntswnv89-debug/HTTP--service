#pragma once

#include "gateway/AgentGatewayService.h"
#include "router/RouterHandler.h"

#include <memory>

namespace learning
{

class AgentHandler : public http::router::RouterHandler
{
public:
    explicit AgentHandler(std::shared_ptr<gateway::AgentGatewayService> gateway);
    void handle(const http::HttpRequest& req, http::HttpResponse* resp) override;

private:
    std::shared_ptr<gateway::AgentGatewayService> gateway_;
};

} // namespace learning
