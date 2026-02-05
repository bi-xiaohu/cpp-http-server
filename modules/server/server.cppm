// server.cppm - 服务器模块接口
// 提供完整的HTTP服务器

export module httpserver.server;

import httpserver.http;
import httpserver.router;
import httpserver.middleware;
import httpserver.net;
import <memory>;
import <atomic>;
import <cstdint>;

export namespace httpserver::server {

// 前向声明（ThreadPool实现在.cpp中）
class ThreadPool;

// ============================================================================
// HttpServer - HTTP服务器主类
// ============================================================================

class HttpServer {
public:
    explicit HttpServer(uint16_t port = 8080);
    ~HttpServer();
    
    // ========================================================================
    // 路由配置
    // ========================================================================
    
    void get(const std::string& pattern, router::Handler handler);
    void post(const std::string& pattern, router::Handler handler);
    void put(const std::string& pattern, router::Handler handler);
    void delete_(const std::string& pattern, router::Handler handler);
    
    // ========================================================================
    // 中间件配置
    // ========================================================================
    
    void use(middleware::Middleware middleware);
    
    // ========================================================================
    // 服务器控制
    // ========================================================================
    
    void run();   // 启动服务器（阻塞）
    void stop();  // 停止服务器
    
    // ========================================================================
    // 配置选项
    // ========================================================================
    
    void set_thread_pool_size(size_t size);
    
private:
    void handle_connection(net::TcpConnection conn);
    
    uint16_t port_;
    std::unique_ptr<net::TcpListener> listener_;
    std::unique_ptr<ThreadPool> thread_pool_;
    router::Router router_;
    middleware::MiddlewareChain middleware_chain_;
    std::atomic<bool> running_{false};
};

} // namespace httpserver::server
