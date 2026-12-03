#pragma once

#include <memory>

#include "gateway/AIGatewayService.h"
#include "router/RouterHandler.h"

namespace learning
{

class ChatHandler : public http::router::RouterHandler
{
public:
    explicit ChatHandler(std::shared_ptr<gateway::AIGatewayService> gateway);
    void handle(const http::HttpRequest& req, http::HttpResponse* resp) override;

private:
    std::shared_ptr<gateway::AIGatewayService> gateway_;
};

} // namespace learning
