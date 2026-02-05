#pragma once

#include <memory>
#include <atomic>
#include <cstdint>
#include "http.hpp"
#include "router.hpp"
#include "middleware.hpp"
#include "net.hpp"

namespace httpserver {
namespace server {

class ThreadPool;

class HttpServer {
public:
    explicit HttpServer(uint16_t port = 8080);
    ~HttpServer();
    
    void get(const std::string& pattern, router::Handler handler);
    void post(const std::string& pattern, router::Handler handler);
    void put(const std::string& pattern, router::Handler handler);
    void delete_(const std::string& pattern, router::Handler handler);
    
    void use(middleware::Middleware middleware);
    
    void run();
    void stop();
    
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

} // namespace server
} // namespace httpserver
