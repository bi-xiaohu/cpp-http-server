#pragma once

// 主入口头文件，包含所有公共API

#include "core.hpp"
#include "net.hpp"
#include "http.hpp"
#include "router.hpp"
#include "middleware.hpp"
#include "server.hpp"

namespace httpserver {

using server::HttpServer;
using http::HttpRequest;
using http::HttpResponse;
using http::HttpMethod;
using router::Handler;
using middleware::Middleware;
using middleware::logger_middleware;
using middleware::cors_middleware;

} // namespace httpserver
