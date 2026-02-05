#pragma once

#include <functional>
#include <vector>
#include "http.hpp"
#include "router.hpp"

namespace httpserver {
namespace middleware {

using Next = std::function<http::HttpResponse()>;
using Middleware = std::function<http::HttpResponse(const http::HttpRequest&, Next)>;

class MiddlewareChain {
public:
    void use(Middleware middleware);
    
    http::HttpResponse execute(const http::HttpRequest& req, router::Handler final_handler);
    
private:
    std::vector<Middleware> middlewares_;
};

Middleware logger_middleware();
Middleware cors_middleware(const std::string& allow_origin = "*");

} // namespace middleware
} // namespace httpserver
