// middleware.cppm - 中间件模块接口
// 提供责任链模式的中间件系统

export module httpserver.middleware;

import httpserver.http;
import httpserver.router;
import <functional>;
import <vector>;
import <string>;

export namespace httpserver::middleware {

// ============================================================================
// Middleware类型定义
// ============================================================================

using Next = std::function<http::HttpResponse()>;
using Middleware = std::function<http::HttpResponse(const http::HttpRequest&, Next)>;

// ============================================================================
// MiddlewareChain - 中间件链
// ============================================================================

class MiddlewareChain {
public:
    void use(Middleware middleware);
    
    // 执行中间件链，最后调用final_handler
    http::HttpResponse execute(const http::HttpRequest& req, router::Handler final_handler);
    
private:
    std::vector<Middleware> middlewares_;
};

// ============================================================================
// 内置中间件
// ============================================================================

// 日志中间件：记录请求和响应时间
Middleware logger_middleware();

// CORS中间件：添加跨域头
Middleware cors_middleware(const std::string& allow_origin = "*");

} // namespace httpserver::middleware
