#pragma once

#include <memory>
#include <string>

#include "gateway/AIGatewayService.h"
#include "gateway/AgentGatewayService.h"
#include "http/HttpServer.h"

namespace learning
{

class LearningServer
{
public:
    LearningServer(int port,
                   const std::string& name,
                   std::shared_ptr<gateway::AIGatewayService> gateway,
                   std::shared_ptr<gateway::AgentGatewayService> agentGateway,
                   muduo::net::TcpServer::Option option = muduo::net::TcpServer::kNoReusePort);

    void setThreadNum(int numThreads);
    void start();

private:
    void initializeRouter();
    void initializeMiddleware();

    http::HttpServer httpServer_;
    std::shared_ptr<gateway::AIGatewayService> gateway_;
    std::shared_ptr<gateway::AgentGatewayService> agentGateway_;
};

} // namespace learning
