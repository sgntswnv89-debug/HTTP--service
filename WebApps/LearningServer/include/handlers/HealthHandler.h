#pragma once

#include "router/RouterHandler.h"

namespace learning
{

class HealthHandler : public http::router::RouterHandler
{
public:
    void handle(const http::HttpRequest& req, http::HttpResponse* resp) override;
};

} // namespace learning
