# 实现指南

本文档为开发者提供模块实现的详细指导和建议。

---

## 📋 实现顺序

严格按照**自底向上**的依赖顺序实现：

```
1. Core (无依赖) 
   ↓
2. Network (依赖Core)
   ↓
3. HTTP (依赖Core + Network)
   ↓
4. Router (依赖HTTP)
   ↓
5. Middleware (依赖HTTP + Router)
   ↓
6. Server (依赖所有模块)
```

---

## 模块一：Core (`src/core/`)

### 实现优先级：⭐⭐⭐ 高

### 文件结构
```
src/core/
├── buffer.cpp          # Buffer类实现
└── string_utils.cpp    # 字符串工具函数
```

### 关键实现点

#### 1. `Buffer` 类 (buffer.cpp)
**目标**：可移动的动态缓冲区，支持追加和消费操作

```cpp
// 实现要点：
- 构造函数：使用 std::make_unique<char[]>(capacity) 分配内存
- append()：检查容量，必要时调用 reserve() 扩容（2倍增长策略）
- consume()：移动数据到buffer开头（使用 std::memmove）
- 移动构造/赋值：窃取资源，置空source对象
```

**测试建议**：
```cpp
Buffer buf(16);
buf.append("Hello");           // size=5
buf.append(" World");          // size=11
buf.consume(6);                // 消费"Hello ", size=5
assert(std::string(buf.data(), buf.size()) == "World");
```

#### 2. `Result<T>` 模板 (已在头文件中完成)
**注意**：C++23 会有 `std::expected<T,E>`，我们的实现是简化版

#### 3. 字符串工具 (string_utils.cpp)
```cpp
std::string trim(const std::string& str) {
    // 使用 std::find_if_not + iterators 找到首尾非空格位置
}

std::string to_lower(const std::string& str) {
    // 考虑使用 std::ranges::transform (C++20)
    std::string result = str;
    std::ranges::transform(result, result.begin(), ::tolower);
    return result;
}
```

**C++20增强建议**：
- 使用 `std::string_view` 作为参数类型（避免拷贝）
- 考虑添加 `std::span<const char>` 重载

---

## 模块二：Network (`src/net/`)

### 实现优先级：⭐⭐⭐ 高

### 文件结构
```
src/net/
├── socket.cpp          # Socket RAII封装
├── tcp_listener.cpp    # TCP监听器
├── tcp_connection.cpp  # TCP连接管理
├── thread_pool.cpp     # 线程池（可选，放在server模块也可）
└── network_init.cpp    # 平台初始化
```

### 关键实现点

#### 1. 平台初始化 (network_init.cpp)
```cpp
void init_network() {
#ifdef _WIN32
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif
    // Linux/Unix: 无需初始化
}

void cleanup_network() {
#ifdef _WIN32
    WSACleanup();
#endif
}
```

**重要**：在程序启动时调用 `init_network()`

#### 2. `Socket` 类 (socket.cpp)
**RAII核心**：析构函数自动关闭socket

```cpp
Socket::~Socket() {
    close();
}

void Socket::close() {
    if (fd_ != INVALID_SOCKET_VALUE) {
#ifdef _WIN32
        closesocket(fd_);
#else
        ::close(fd_);
#endif
        fd_ = INVALID_SOCKET_VALUE;
    }
}

// bind实现
Result<void> Socket::bind(const std::string& ip, uint16_t port) {
    // 1. 创建socket: socket(AF_INET, SOCK_STREAM, 0)
    // 2. 设置SO_REUSEADDR选项
    // 3. 填充sockaddr_in结构
    // 4. 调用::bind()
    // 5. 失败返回 Result<void>::err(error_message)
}
```

**错误处理技巧**：
```cpp
#ifdef _WIN32
    int error = WSAGetLastError();
#else
    int error = errno;
#endif
std::string error_msg = std::strerror(error);
```

#### 3. `TcpConnection` 类 (tcp_connection.cpp)
**难点**：按行读取（处理\r\n分隔符）

```cpp
Result<std::string> TcpConnection::read_line() {
    while (true) {
        // 1. 在read_buffer_中查找 \r\n
        // 2. 找到则返回该行，consume掉
        // 3. 未找到则从socket读取更多数据到buffer
        // 4. 连接关闭或超时返回错误
    }
}
```

**性能优化**：使用 `std::string::find()` 查找 `\r\n`

#### 4. `ThreadPool` 类 (thread_pool.cpp)
**经典实现**：生产者-消费者模式

```cpp
ThreadPool::ThreadPool(size_t num_threads) : stop_(false) {
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(mutex_);
                    cv_.wait(lock, [this] { 
                        return stop_ || !tasks_.empty(); 
                    });
                    if (stop_ && tasks_.empty()) return;
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                task(); // 在锁外执行任务
            }
        });
    }
}
```

**C++20增强**：可考虑使用 `std::jthread`（自动join）

---

## 模块三：HTTP (`src/http/`)

### 实现优先级：⭐⭐⭐ 高

### 文件结构
```
src/http/
├── http_method.cpp     # 枚举转换
├── http_request.cpp    # 请求类
├── http_response.cpp   # 响应类
└── http_parser.cpp     # 协议解析（最复杂）
```

### 关键实现点

#### 1. `HttpMethod` 转换 (http_method.cpp)
```cpp
std::string to_string(HttpMethod method) {
    switch (method) {
        case HttpMethod::GET: return "GET";
        case HttpMethod::POST: return "POST";
        // ... 其他方法
    }
}

std::optional<HttpMethod> from_string(const std::string& str) {
    static const std::unordered_map<std::string, HttpMethod> map = {
        {"GET", HttpMethod::GET},
        {"POST", HttpMethod::POST},
        // ...
    };
    auto it = map.find(str);
    return it != map.end() ? std::optional{it->second} : std::nullopt;
}
```

**C++20增强**：考虑使用 `constexpr` map（C++20 constexpr增强）

#### 2. `HttpParser` 解析器 (http_parser.cpp)
**难点**：健壮的错误处理

```cpp
Result<HttpRequest> HttpParser::parse(TcpConnection& conn) {
    HttpRequest req;
    
    // 1. 解析请求行
    auto line_result = conn.read_line();
    if (!line_result) return Result<HttpRequest>::err(line_result.error());
    
    auto parse_line_result = parse_request_line(line_result.value(), req);
    if (!parse_line_result) return Result<HttpRequest>::err(...);
    
    // 2. 解析headers（循环读取直到空行）
    auto headers_result = parse_headers(conn, req);
    if (!headers_result) return Result<HttpRequest>::err(...);
    
    // 3. 解析body（根据Content-Length）
    auto body_result = parse_body(conn, req);
    if (!body_result) return Result<HttpRequest>::err(...);
    
    return Result<HttpRequest>::ok(std::move(req));
}
```

**解析请求行示例**：
```cpp
// "GET /path?query=1 HTTP/1.1"
Result<void> parse_request_line(const std::string& line, HttpRequest& req) {
    std::istringstream iss(line);
    std::string method, uri, version;
    iss >> method >> uri >> version;
    
    // 1. 解析method
    auto method_opt = from_string(method);
    if (!method_opt) return Result<void>::err("Invalid HTTP method");
    
    // 2. 分离path和query (查找'?')
    size_t pos = uri.find('?');
    req.set_path(uri.substr(0, pos));
    if (pos != std::string::npos) {
        req.set_query(uri.substr(pos + 1));
    }
    
    // 3. 验证version
    req.set_version(version);
    return Result<void>::ok();
}
```

#### 3. `HttpResponse` 序列化 (http_response.cpp)
```cpp
std::string HttpResponse::to_string() const {
    std::ostringstream oss;
    
    // 状态行
    oss << "HTTP/1.1 " << status_code_ << " " 
        << status_message(status_code_) << "\r\n";
    
    // Headers
    for (const auto& [name, value] : headers_) {
        oss << name << ": " << value << "\r\n";
    }
    
    // Content-Length自动添加
    if (!body_.empty() && headers_.find("Content-Length") == headers_.end()) {
        oss << "Content-Length: " << body_.size() << "\r\n";
    }
    
    // 空行
    oss << "\r\n";
    
    // Body
    oss << body_;
    
    return oss.str();
}
```

**C++20增强**：使用 `std::format` 代替 `ostringstream`
```cpp
std::string line = std::format("HTTP/1.1 {} {}\r\n", 
                                status_code_, 
                                status_message(status_code_));
```

---

## 模块四：Router (`src/router/`)

### 实现优先级：⭐⭐ 中

### 文件结构
```
src/router/
├── route.cpp          # 单个路由
└── router.cpp         # 路由表
```

### 关键实现点

#### 1. 路径参数解析
**难点**：将 `/users/:id` 转换为正则表达式

```cpp
void Route::compile_pattern() {
    std::string regex_pattern = pattern_;
    
    // 1. 提取参数名（找到所有 :name）
    std::regex param_regex(R"(:([a-zA-Z_][a-zA-Z0-9_]*))");
    std::smatch match;
    std::string::const_iterator search_start(pattern_.cbegin());
    
    while (std::regex_search(search_start, pattern_.cend(), match, param_regex)) {
        param_names_.push_back(match[1].str());
        search_start = match.suffix().first;
    }
    
    // 2. 替换 :name 为 ([^/]+)
    regex_pattern = std::regex_replace(regex_pattern, param_regex, R"(([^/]+))");
    
    // 3. 编译正则
    regex_ = std::regex(regex_pattern);
}
```

**提取参数值**：
```cpp
std::optional<std::unordered_map<std::string, std::string>>
Route::extract_params(const std::string& path) const {
    std::smatch match;
    if (!std::regex_match(path, match, regex_)) {
        return std::nullopt;
    }
    
    std::unordered_map<std::string, std::string> params;
    for (size_t i = 0; i < param_names_.size(); ++i) {
        params[param_names_[i]] = match[i + 1].str(); // match[0]是完整匹配
    }
    return params;
}
```

**C++20增强**：使用 `std::ranges` 处理参数列表

---

## 模块五：Middleware (`src/middleware/`)

### 实现优先级：⭐⭐ 中

### 文件结构
```
src/middleware/
├── middleware_chain.cpp   # 链执行逻辑
├── logger.cpp            # 日志中间件
└── cors.cpp              # CORS中间件
```

### 关键实现点

#### 1. 中间件链执行 (middleware_chain.cpp)
**难点**：递归调用 Next

```cpp
HttpResponse MiddlewareChain::execute(
    const HttpRequest& req, 
    Handler final_handler
) {
    size_t index = 0;
    
    // 创建递归的next函数
    std::function<HttpResponse()> next;
    next = [&, this]() -> HttpResponse {
        if (index >= middlewares_.size()) {
            // 到达链末端，调用最终handler
            return final_handler(req);
        }
        
        auto middleware = middlewares_[index++];
        return middleware(req, next); // 中间件决定是否调用next
    };
    
    return next();
}
```

#### 2. Logger中间件示例
```cpp
Middleware logger_middleware() {
    return [](const HttpRequest& req, Next next) {
        // 请求前
        auto start = std::chrono::steady_clock::now();
        std::cout << req.method() << " " << req.path() << std::endl;
        
        // 调用下一个中间件/handler
        auto response = next();
        
        // 响应后
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start
        );
        std::cout << "Response: " << response.status_code() 
                  << " (" << duration.count() << "ms)" << std::endl;
        
        return response;
    };
}
```

---

## 模块六：Server (`src/server/`)

### 实现优先级：⭐⭐⭐ 高（最后实现）

### 文件结构
```
src/server/
├── http_server.cpp      # 主服务器类
└── thread_pool.cpp      # 如未在Network模块实现
```

### 关键实现点

#### 1. 服务器主循环
```cpp
void HttpServer::run() {
    // 1. 初始化网络
    net::init_network();
    
    // 2. 创建监听器
    auto listener_result = net::TcpListener::bind("0.0.0.0", port_);
    if (!listener_result) {
        throw std::runtime_error("Failed to bind: " + listener_result.error());
    }
    listener_ = std::make_unique<net::TcpListener>(
        std::move(listener_result.value())
    );
    
    // 3. 创建线程池
    thread_pool_ = std::make_unique<ThreadPool>(/* size */);
    
    running_ = true;
    
    // 4. 主循环
    while (running_) {
        auto conn_result = listener_->accept();
        if (!conn_result) {
            if (running_) { // 只在运行时报错
                std::cerr << "Accept error: " << conn_result.error() << std::endl;
            }
            continue;
        }
        
        // 5. 提交到线程池
        thread_pool_->submit([this, conn = std::move(conn_result.value())]() mutable {
            handle_connection(std::move(conn));
        });
    }
    
    // 6. 清理
    net::cleanup_network();
}
```

#### 2. 连接处理
```cpp
void HttpServer::handle_connection(net::TcpConnection conn) {
    try {
        // 1. 解析请求
        auto req_result = http::HttpParser::parse(conn);
        if (!req_result) {
            // 发送400 Bad Request
            auto error_resp = http::HttpResponse()
                .status(400)
                .body("Bad Request: " + req_result.error());
            conn.write_all(error_resp.to_string());
            return;
        }
        
        auto& req = req_result.value();
        
        // 2. 路由匹配
        auto match_result = router_.match(req);
        if (!match_result) {
            // 404 Not Found
            auto resp = http::HttpResponse().status(404).body("Not Found");
            conn.write_all(resp.to_string());
            return;
        }
        
        auto [handler, params] = std::move(match_result.value());
        req.set_path_params(params);
        
        // 3. 执行中间件链
        auto response = middleware_chain_.execute(req, handler);
        
        // 4. 发送响应
        conn.write_all(response.to_string());
        
    } catch (const std::exception& e) {
        // 500 Internal Server Error
        auto resp = http::HttpResponse()
            .status(500)
            .body("Internal Server Error");
        try {
            conn.write_all(resp.to_string());
        } catch (...) {
            // 连接可能已断开，忽略
        }
    }
}
```

---

## 🧪 测试策略

### 单元测试（推荐顺序）

1. **Core模块测试** (`tests/test_core.cpp`)
   - Buffer追加、消费、扩容
   - Result ok/err状态
   - 字符串工具函数

2. **Network模块测试**
   - Socket创建、bind、listen
   - 本地连接测试（localhost）
   - 数据收发

3. **HTTP模块测试**
   - 请求行解析（各种格式）
   - Header解析（大小写不敏感）
   - Body解析（Content-Length）
   - 响应序列化

4. **集成测试**
   - 启动服务器，使用 `curl` 测试：
   ```bash
   curl http://localhost:8080/
   curl http://localhost:8080/users/123
   curl -X POST -d "test" http://localhost:8080/echo
   ```

### 调试技巧

- **日志**：在关键点打印日志
- **GDB/LLDB**：断点调试网络IO
- **Wireshark**：抓包查看HTTP原始数据
- **valgrind**：内存泄漏检测（Linux）

---

## 🚀 C++20 特性应用建议

### 已在接口中体现
- `std::optional` - 可选值
- `std::function` - 回调函数
- `std::unique_ptr` - 独占所有权

### 可增强的地方

#### 1. Concepts（类型约束）
```cpp
template<typename T>
concept Handler = std::invocable<T, const HttpRequest&> &&
                  std::same_as<std::invoke_result_t<T, const HttpRequest&>, 
                               HttpResponse>;

void add_route(HttpMethod method, const std::string& pattern, Handler auto handler);
```

#### 2. Ranges（范围算法）
```cpp
// 处理headers
auto lowercase_headers = headers 
    | std::views::transform([](auto& p) { 
        return std::pair{to_lower(p.first), p.second}; 
    });
```

#### 3. std::format（格式化）
```cpp
std::string status_line = std::format("HTTP/1.1 {} {}\r\n", 
                                       status_code, 
                                       status_text);
```

#### 4. Coroutines（异步IO扩展）
```cpp
// 未来扩展：协程处理器
Task<HttpResponse> async_handler(const HttpRequest& req) {
    auto data = co_await fetch_from_db(req.path_param("id"));
    co_return HttpResponse().json(data);
}
```

#### 5. std::span（零拷贝视图）
```cpp
Result<std::span<const char>> recv_span(size_t len);
```

---

## ⚠️ 常见陷阱

1. **忘记调用 `init_network()`**（Windows上会失败）
2. **字节序错误**：使用 `htons()` 转换端口
3. **缓冲区溢出**：始终检查 `recv()` 返回值
4. **忘记处理 SIGPIPE**（Linux）：socket写入已关闭连接
5. **中间件忘记调用 next()**：会导致请求卡住
6. **路径参数正则转义**：特殊字符需要转义

---

## 📚 参考实现

可参考以下开源项目学习：

- **Crow** - 轻量级C++ HTTP框架
- **httplib** - 单文件header-only HTTP库  
- **Pistache** - 现代C++ REST框架
- **Boost.Beast** - Boost的HTTP/WebSocket库

但**建议自己实现**以深入理解原理！

---

## ✅ 完成检查清单

每实现一个模块后，确认：

- [ ] 所有公开API已实现
- [ ] RAII资源管理正确（无泄漏）
- [ ] 错误处理健全（返回Result而非崩溃）
- [ ] 移动语义正确实现
- [ ] 跨平台编译通过（Windows+Linux）
- [ ] 单元测试通过
- [ ] 代码有适当注释

---

**祝编码愉快！遇到问题随时查阅 `doc/` 下的文档。**
