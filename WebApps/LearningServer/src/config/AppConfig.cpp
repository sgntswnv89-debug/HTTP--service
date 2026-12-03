#include "config/AppConfig.h"

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace
{

std::string environment(const char* name, const std::string& fallback = "")
{
    const char* value = std::getenv(name);
    return value == nullptr ? fallback : value;
}

long positiveNumber(const char* name, long fallback)
{
    const std::string value = environment(name);
    if (value.empty())
    {
        return fallback;
    }

    try
    {
        const long parsed = std::stol(value);
        if (parsed <= 0)
        {
            throw std::invalid_argument("not positive");
        }
        return parsed;
    }
    catch (const std::exception&)
    {
        throw std::runtime_error(std::string(name) + " must be a positive integer");
    }
}

} // namespace

namespace learning
{
namespace config
{

AppConfig AppConfig::fromEnvironment()
{
    AppConfig config;
    config.server.port = static_cast<int>(positiveNumber("SERVER_PORT", 8080));
    config.server.threadCount = static_cast<int>(positiveNumber("SERVER_THREADS", 4));
    config.gateway.maxConcurrentRequests =
        static_cast<int>(positiveNumber("LLM_MAX_CONCURRENT_REQUESTS", 4));
    config.gateway.maxConcurrentAgentRequests =
        static_cast<int>(positiveNumber("AGENT_MAX_CONCURRENT_REQUESTS", 4));
    config.deepSeek.apiKey = environment("DEEPSEEK_API_KEY");
    config.deepSeek.baseUrl = environment("DEEPSEEK_BASE_URL", "https://api.deepseek.com");
    config.deepSeek.model = environment("DEEPSEEK_MODEL", "deepseek-v4-flash");
    config.deepSeek.connectTimeoutMs = positiveNumber("LLM_CONNECT_TIMEOUT_MS", 3000);
    config.deepSeek.requestTimeoutMs = positiveNumber("LLM_REQUEST_TIMEOUT_MS", 60000);
    config.agentService.baseUrl =
        environment("AGENT_SERVICE_BASE_URL", "http://127.0.0.1:8000");
    config.agentService.internalToken = environment("AGENT_INTERNAL_TOKEN");
    config.agentService.connectTimeoutMs =
        positiveNumber("AGENT_CONNECT_TIMEOUT_MS", 1000);
    config.agentService.requestTimeoutMs =
        positiveNumber("AGENT_REQUEST_TIMEOUT_MS", 60000);
    return config;
}

void AppConfig::validate() const
{
    if (server.port <= 0 || server.port > 65535)
    {
        throw std::runtime_error("SERVER_PORT must be between 1 and 65535");
    }
    if (deepSeek.apiKey.empty())
    {
        throw std::runtime_error("DEEPSEEK_API_KEY is required");
    }
    if (deepSeek.baseUrl.empty() || deepSeek.model.empty())
    {
        throw std::runtime_error("DeepSeek base URL and model must not be empty");
    }
    if (agentService.baseUrl.empty())
    {
        throw std::runtime_error("AGENT_SERVICE_BASE_URL must not be empty");
    }
    if (agentService.internalToken.empty())
    {
        throw std::runtime_error("AGENT_INTERNAL_TOKEN is required");
    }
}

} // namespace config
} // namespace learning
