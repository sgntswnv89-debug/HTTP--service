#pragma once

#include "agent/AgentServiceTypes.h"
#include "ai/DeepSeekClient.h"

namespace learning
{
namespace config
{

struct ServerConfig
{
    int port = 8080;
    int threadCount = 4;
};

struct GatewayConfig
{
    int maxConcurrentRequests = 4;
    int maxConcurrentAgentRequests = 4;
};

struct AppConfig
{
    ServerConfig server;
    GatewayConfig gateway;
    ai::DeepSeekConfig deepSeek;
    agent::AgentServiceConfig agentService;

    static AppConfig fromEnvironment();
    void validate() const;
};

} // namespace config
} // namespace learning
