# 模块设计文档

## 模块总览

| 模块名称 | 命名空间 | 主要职责 | 依赖模块 |
|---------|---------|---------|---------|
| Core | `httpserver::core` | 基础类型、工具函数 | 无 |
| Network | `httpserver::net` | TCP连接、监听器 | Core |
| HTTP | `httpserver::http` | 协议解析、请求响应 | Core, Network |
| Router | `httpserver::router` | 路由匹配、分发 | HTTP |
| Middleware | `httpserver::middleware` | 中间件链 | HTTP, Router |
| Server | `httpserver::server` | 服务器主类 | 所有模块 |

---

## 1. Core 模块

### 1.1 主要类型

#### `Buffer`
```cpp
class Buffer {
public:
    Buffer(size_t capacity = 4096);
    
    void append(const char* data, size_t len);
    std::string_view view() const;
    void consume(size_t n);
    
    // 移动语义
    Buffer(Buffer&&) noexcept;
    Buffer& operator=(Buffer&&) noexcept;
};
```

#### `Result<T>` (C++23 std::expected 的简化版)
```cpp
template<typename T, typename E = std::string>
class Result {
public:
    bool is_ok() const;
    T& value();
    const E& error() const;
    
    static Result ok(T value);
    static Result err(E error);
};
```

### 1.2 工具函数
- 字符串处理：`trim()`, `split()`, `to_lower()`
- 编码解码：`url_decode()`, `url_encode()`
- 日期时间：`format_http_date()`

---

## 2. Network 模块

### 2.1 `Socket` 类
```cpp
class Socket {
public:
    explicit Socket(int fd = -1);
    ~Socket(); // RAII关闭fd
    
    Result<void> bind(const std::string& ip, uint16_t port);
    Result<void> listen(int backlog = 128);
    Result<Socket> accept();
    
    Result<size_t> send(const char* data, size_t len);
    Result<size_t> recv(char* buffer, size_t len);
    
    void close();
    int fd() const { return fd_; }
    
    // 不可拷贝，可移动
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&&) noexcept;
    Socket& operator=(Socket&&) noexcept;
    
private:
    int fd_;
};
```

### 2.2 `TcpListener` 类
```cpp
class TcpListener {
public:
    static Result<TcpListener> bind(const std::string& addr, uint16_t port);
    
    Result<TcpConnection> accept();
    void close();
    
private:
    Socket socket_;
};
```

### 2.3 `TcpConnection` 类
```cpp
class TcpConnection {
public:
    Result<std::string> read_line();
    Result<size_t> read(char* buffer, size_t len);
    Result<void> write(const std::string& data);
    Result<void> write_all(const std::string& data);
    
    void set_timeout(int seconds);
    
private:
    Socket socket_;
    Buffer read_buffer_;
};
```

### 2.4 `ThreadPool` 类
```cpp
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency());
    ~ThreadPool();
    
    template<typename F>
    auto submit(F&& task) -> std::future<decltype(task())>;
    
    void shutdown();
    
private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stop_;
};
```

---

## 3. HTTP 模块

### 3.1 `HttpMethod` 枚举
```cpp
enum class HttpMethod {
    GET, POST, PUT, DELETE, 
    PATCH, HEAD, OPTIONS
};

std::string to_string(HttpMethod method);
std::optional<HttpMethod> from_string(const std::string& str);
```

### 3.2 `HttpRequest` 类
```cpp
class HttpRequest {
public:
    HttpMethod method() const;
    const std::string& path() const;
    const std::string& query() const;
    std::string version() const;
    
    std::optional<std::string> header(const std::string& name) const;
    const std::unordered_map<std::string, std::string>& headers() const;
    
    const std::string& body() const;
    
    // 解析查询参数
    std::optional<std::string> query_param(const std::string& key) const;
    
private:
    HttpMethod method_;
    std::string path_;
    std::string query_;
    std::string version_;
    std::unordered_map<std::string, std::string> headers_;
    std::string body_;
};
```

### 3.3 `HttpResponse` 类
```cpp
class HttpResponse {
public:
    HttpResponse() : status_code_(200) {}
    
    HttpResponse& status(int code);
    HttpResponse& header(const std::string& name, const std::string& value);
    HttpResponse& body(std::string content);
    HttpResponse& json(const std::string& json_str);
    HttpResponse& html(const std::string& html);
    
    std::string to_string() const; // 序列化为HTTP响应
    
private:
    int status_code_;
    std::unordered_map<std::string, std::string> headers_;
    std::string body_;
};
```

### 3.4 `HttpParser` 类
```cpp
class HttpParser {
public:
    static Result<HttpRequest> parse(TcpConnection& conn);
    
private:
    static Result<void> parse_request_line(const std::string& line, HttpRequest& req);
    static Result<void> parse_headers(TcpConnection& conn, HttpRequest& req);
    static Result<void> parse_body(TcpConnection& conn, HttpRequest& req);
};
```

---

## 4. Router 模块

### 4.1 `Handler` 类型定义
```cpp
using Handler = std::function<HttpResponse(const HttpRequest&)>;
```

### 4.2 `Route` 类
```cpp
class Route {
public:
    Route(HttpMethod method, std::string pattern, Handler handler);
    
    bool matches(HttpMethod method, const std::string& path) const;
    std::optional<std::unordered_map<std::string, std::string>> 
        extract_params(const std::string& path) const;
    
    const Handler& handler() const;
    
private:
    HttpMethod method_;
    std::string pattern_; // 如 "/users/:id"
    std::regex regex_;
    std::vector<std::string> param_names_;
    Handler handler_;
};
```

### 4.3 `Router` 类
```cpp
class Router {
public:
    void add_route(HttpMethod method, const std::string& pattern, Handler handler);
    
    // 便捷方法
    void get(const std::string& pattern, Handler handler);
    void post(const std::string& pattern, Handler handler);
    void put(const std::string& pattern, Handler handler);
    void delete_(const std::string& pattern, Handler handler);
    
    std::optional<std::pair<Handler, std::unordered_map<std::string, std::string>>>
        match(const HttpRequest& req) const;
    
private:
    std::vector<Route> routes_;
};
```

---

## 5. Middleware 模块

### 5.1 `Middleware` 类型定义
```cpp
using Next = std::function<HttpResponse()>;
using Middleware = std::function<HttpResponse(const HttpRequest&, Next)>;
```

### 5.2 `MiddlewareChain` 类
```cpp
class MiddlewareChain {
public:
    void use(Middleware middleware);
    
    HttpResponse execute(const HttpRequest& req, Handler final_handler);
    
private:
    std::vector<Middleware> middlewares_;
};
```

### 5.3 内置中间件

#### `LoggerMiddleware`
```cpp
Middleware logger_middleware();
```

#### `CorsMiddleware`
```cpp
Middleware cors_middleware(const std::string& allow_origin = "*");
```

#### `StaticFileMiddleware`
```cpp
Middleware static_file_middleware(const std::string& root_dir);
```

---

## 6. Server 模块

### 6.1 `HttpServer` 类
```cpp
class HttpServer {
public:
    explicit HttpServer(uint16_t port = 8080);
    
    // 路由配置
    void get(const std::string& pattern, Handler handler);
    void post(const std::string& pattern, Handler handler);
    // ... 其他HTTP方法
    
    // 中间件配置
    void use(Middleware middleware);
    
    // 服务器控制
    void run();
    void stop();
    
    // 配置
    void set_thread_pool_size(size_t size);
    void set_timeout(int seconds);
    
private:
    void handle_connection(TcpConnection conn);
    
    uint16_t port_;
    std::unique_ptr<TcpListener> listener_;
    std::unique_ptr<ThreadPool> thread_pool_;
    Router router_;
    MiddlewareChain middleware_chain_;
    std::atomic<bool> running_{false};
};
```

---

## 模块依赖图

```
        ┌─────────┐
        │  Core   │
        └────┬────┘
             │
        ┌────▼────┐
        │ Network │
        └────┬────┘
             │
        ┌────▼────┐
        │  HTTP   │
        └────┬────┘
             │
     ┌───────┴───────┐
     │               │
┌────▼────┐    ┌─────▼──────┐
│ Router  │    │ Middleware │
└────┬────┘    └─────┬──────┘
     │               │
     └───────┬───────┘
             │
        ┌────▼────┐
        │ Server  │
        └─────────┘
```
