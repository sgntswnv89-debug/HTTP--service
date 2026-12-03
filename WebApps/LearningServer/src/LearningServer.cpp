#include "LearningServer.h"

#include "handlers/ChatHandler.h"
#include "handlers/AgentHandler.h"
#include "handlers/HealthHandler.h"
#include "middleware/cors/CorsMiddleware.h"

#include <utility>

namespace learning
{

LearningServer::LearningServer(int port,
                               const std::string& name,
                               std::shared_ptr<gateway::AIGatewayService> gateway,
                               std::shared_ptr<gateway::AgentGatewayService> agentGateway,
                               muduo::net::TcpServer::Option option)
    : httpServer_(port, name, false, option),
      gateway_(std::move(gateway)),
      agentGateway_(std::move(agentGateway))
{
    initializeMiddleware();
    initializeRouter();
}

void LearningServer::setThreadNum(int numThreads)
{
    httpServer_.setThreadNum(numThreads);
}

void LearningServer::start()
{
    httpServer_.start();
}

void LearningServer::initializeMiddleware()
{
    httpServer_.addMiddleware(std::make_shared<http::middleware::CorsMiddleware>());
}

void LearningServer::initializeRouter()
{
    httpServer_.Get("/health", std::make_shared<HealthHandler>());
    httpServer_.Post("/api/chat", std::make_shared<ChatHandler>(gateway_));
    httpServer_.Post("/api/agent/run", std::make_shared<AgentHandler>(agentGateway_));
}

} // namespace learning
