#include "LearningServer.h"
#include "ai/DeepSeekClient.h"
#include "agent/AgentServiceClient.h"
#include "client/CurlHttpClient.h"
#include "config/AppConfig.h"
#include "gateway/AIGatewayService.h"
#include "gateway/AgentGatewayService.h"

#include <muduo/base/Logging.h>

#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <unistd.h>

int main(int argc, char* argv[])
{
    try
    {
        learning::config::AppConfig config =
            learning::config::AppConfig::fromEnvironment();

        int opt = 0;
        while ((opt = getopt(argc, argv, "p:")) != -1)
        {
            if (opt == 'p')
            {
                config.server.port = std::stoi(optarg);
            }
        }
        config.validate();

        auto httpClient = std::make_shared<http::client::CurlHttpClient>();
        auto llmClient = std::make_shared<learning::ai::DeepSeekClient>(
            config.deepSeek, httpClient);
        auto gateway = std::make_shared<learning::gateway::AIGatewayService>(
            llmClient, config.gateway.maxConcurrentRequests);
        auto agentClient = std::make_shared<learning::agent::AgentServiceClient>(
            config.agentService, httpClient);
        auto agentGateway = std::make_shared<learning::gateway::AgentGatewayService>(
            agentClient, config.gateway.maxConcurrentAgentRequests);

        muduo::Logger::setLogLevel(muduo::Logger::INFO);
        learning::LearningServer server(
            config.server.port, "LearningServer", gateway, agentGateway);
        server.setThreadNum(config.server.threadCount);
        server.start();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Failed to start LearningServer: " << error.what() << std::endl;
        return 1;
    }
}
