#include "handlers/HealthHandler.h"

#include <nlohmann/json.hpp>

namespace learning
{

void HealthHandler::handle(const http::HttpRequest& req, http::HttpResponse* resp)
{
    const std::string body = nlohmann::json({
        {"status", "ok"},
        {"service", "learning-server"},
        {"version", "0.2.0"}
    }).dump();

    resp->setStatusLine(req.getVersion(), http::HttpResponse::k200Ok, "OK");
    resp->setContentType("application/json; charset=utf-8");
    resp->setContentLength(body.size());
    resp->setBody(body);
    resp->setCloseConnection(false);
}

} // namespace learning
