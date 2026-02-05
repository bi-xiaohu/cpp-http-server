# 背景知识文档

本文档涵盖实现HTTP服务器所需的现代C++特性和网络编程基础知识。

---

## 1. 现代C++核心特性

### 1.1 智能指针

#### `std::unique_ptr`
- **用途**：独占所有权的资源管理
- **特点**：不可拷贝，可移动
```cpp
// Socket资源管理示例
class TcpConnection {
    std::unique_ptr<Socket> socket_; // 独占socket
public:
    TcpConnection(std::unique_ptr<Socket> sock) 
        : socket_(std::move(sock)) {} // 移动所有权
    
    ~TcpConnection() {
        // socket_自动释放，无需手动close
    }
};
```

#### `std::shared_ptr`
- **用途**：共享所有权（多个对象共享同一资源）
- **典型场景**：连接池、缓存
```cpp
std::shared_ptr<Connection> conn = connection_pool.get();
// 多个地方可以持有conn，最后一个释放时才真正关闭连接
```

### 1.2 移动语义

#### 右值引用 `&&`
```cpp
class Buffer {
    char* data_;
    size_t size_;
public:
    // 移动构造函数：窃取资源而非拷贝
    Buffer(Buffer&& other) noexcept 
        : data_(other.data_), size_(other.size_) {
        other.data_ = nullptr; // 原对象置空
        other.size_ = 0;
    }
    
    // 移动赋值
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            delete[] data_; // 释放自己的资源
            data_ = other.data_; // 窃取对方资源
            size_ = other.size_;
            other.data_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }
};

// 使用std::move触发移动
Buffer buf1(1024);
Buffer buf2 = std::move(buf1); // buf1被"掏空"，buf2获得资源
```

#### 完美转发
```cpp
template<typename F>
auto ThreadPool::submit(F&& task) -> std::future<decltype(task())> {
    // std::forward保持参数的值类别（左值/右值）
    auto wrapped = std::make_shared<std::packaged_task<decltype(task())()>>(
        std::forward<F>(task)
    );
    // ...
}
```

### 1.3 类型安全工具

#### `std::optional<T>`
- **用途**：表示可能不存在的值（替代空指针或特殊值）
```cpp
std::optional<std::string> get_header(const std::string& name) {
    auto it = headers_.find(name);
    if (it != headers_.end()) {
        return it->second; // 有值
    }
    return std::nullopt; // 无值
}

// 使用
if (auto content_type = req.header("Content-Type")) {
    std::cout << "Type: " << *content_type << '\n';
} else {
    std::cout << "No Content-Type header\n";
}
```

#### `std::variant<T...>`
- **用途**：类型安全的联合体
```cpp
using HttpBody = std::variant<std::string, std::vector<uint8_t>, FileHandle>;

HttpBody body = "Hello"; // 当前是字符串
std::visit([](auto&& arg) {
    using T = std::decay_t<decltype(arg)>;
    if constexpr (std::is_same_v<T, std::string>) {
        std::cout << "Text: " << arg;
    } else if constexpr (std::is_same_v<T, std::vector<uint8_t>>) {
        std::cout << "Binary data";
    }
}, body);
```

#### `std::string_view`
- **用途**：非拥有的字符串视图（避免拷贝）
```cpp
void parse_line(std::string_view line) {
    // 不拷贝line，只是引用
    size_t pos = line.find(':');
    std::string_view key = line.substr(0, pos); // 也是视图，无拷贝
}
```

### 1.4 Lambda表达式

```cpp
// 基本形式
auto handler = [](const HttpRequest& req) -> HttpResponse {
    return HttpResponse().body("Hello");
};

// 捕获列表
int count = 0;
auto counter = [&count]() { return ++count; }; // 引用捕获
auto cloner = [count]() { return count; };     // 值捕获
auto all_by_ref = [&]() { /* 捕获所有外部变量的引用 */ };
auto all_by_val = [=]() { /* 捕获所有外部变量的拷贝 */ };

// 泛型lambda (C++14)
auto generic = [](auto x, auto y) { return x + y; };

// 初始化捕获 (C++14)
auto ptr = std::make_unique<int>(42);
auto lambda = [p = std::move(ptr)]() { return *p; }; // 移动到lambda内部
```

### 1.5 RAII (Resource Acquisition Is Initialization)

**核心思想**：资源的生命周期由对象管理，构造时获取，析构时释放。

```cpp
class FileHandle {
    FILE* fp_;
public:
    explicit FileHandle(const char* path) : fp_(fopen(path, "r")) {
        if (!fp_) throw std::runtime_error("Failed to open file");
    }
    
    ~FileHandle() {
        if (fp_) fclose(fp_); // 自动关闭
    }
    
    // 禁止拷贝
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;
    
    // 允许移动
    FileHandle(FileHandle&& other) noexcept : fp_(other.fp_) {
        other.fp_ = nullptr;
    }
};

void read_file() {
    FileHandle file("data.txt");
    // 使用file...
} // 离开作用域，file自动关闭，即使抛异常也安全
```

---

## 2. 并发编程

### 2.1 `std::thread`

```cpp
void worker_function(int id) {
    std::cout << "Worker " << id << " running\n";
}

std::thread t1(worker_function, 1); // 创建线程
t1.join(); // 等待线程结束

// 使用lambda
std::thread t2([]() {
    std::cout << "Lambda thread\n";
});
t2.detach(); // 分离线程，独立运行
```

### 2.2 互斥锁和条件变量

```cpp
class ThreadSafeQueue {
    std::queue<int> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    
public:
    void push(int value) {
        {
            std::lock_guard<std::mutex> lock(mutex_); // RAII锁
            queue_.push(value);
        } // 离开作用域自动解锁
        cv_.notify_one(); // 唤醒等待的线程
    }
    
    int pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this]() { return !queue_.empty(); }); // 等待直到非空
        int value = queue_.front();
        queue_.pop();
        return value;
    }
};
```

### 2.3 `std::future` 和 `std::promise`

```cpp
// Promise-Future配对
std::promise<int> promise;
std::future<int> future = promise.get_future();

std::thread t([&promise]() {
    // 计算结果
    int result = 42;
    promise.set_value(result); // 设置结果
});

int value = future.get(); // 阻塞直到结果可用
t.join();

// std::async 高层接口
auto future = std::async(std::launch::async, []() {
    return expensive_computation();
});
auto result = future.get();
```

---

## 3. 网络编程基础

### 3.1 Socket编程流程

#### 服务端流程
```
1. socket()    - 创建socket
2. bind()      - 绑定地址和端口
3. listen()    - 监听连接
4. accept()    - 接受客户端连接（阻塞）
5. recv/send() - 接收/发送数据
6. close()     - 关闭连接
```

#### 客户端流程
```
1. socket()    - 创建socket
2. connect()   - 连接服务器
3. send/recv() - 发送/接收数据
4. close()     - 关闭连接
```

### 3.2 跨平台差异

| 功能 | Linux/Unix | Windows |
|------|-----------|---------|
| 头文件 | `<sys/socket.h>`, `<netinet/in.h>` | `<winsock2.h>` |
| 初始化 | 无需 | `WSAStartup()` |
| Socket类型 | `int` | `SOCKET` |
| 错误码 | `errno` | `WSAGetLastError()` |
| 关闭socket | `close(fd)` | `closesocket(fd)` |

```cpp
#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    using socket_t = SOCKET;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    using socket_t = int;
#endif
```

### 3.3 地址结构

```cpp
struct sockaddr_in {
    short sin_family;        // AF_INET (IPv4)
    unsigned short sin_port; // 端口号 (网络字节序)
    struct in_addr sin_addr; // IP地址
    char sin_zero[8];        // 填充
};

// 示例
sockaddr_in addr{};
addr.sin_family = AF_INET;
addr.sin_port = htons(8080);           // 主机字节序转网络字节序
addr.sin_addr.s_addr = INADDR_ANY;     // 监听所有接口
```

---

## 4. HTTP协议基础

### 4.1 HTTP请求格式

```
GET /path?query=value HTTP/1.1\r\n
Host: example.com\r\n
User-Agent: MyClient/1.0\r\n
Accept: text/html\r\n
\r\n
[可选的请求体]
```

**组成部分**：
1. **请求行**：方法 路径 版本
2. **请求头**：键值对，每行 `Key: Value`
3. **空行**：`\r\n` 标识头部结束
4. **请求体**：POST等方法携带的数据

### 4.2 HTTP响应格式

```
HTTP/1.1 200 OK\r\n
Content-Type: text/html; charset=utf-8\r\n
Content-Length: 13\r\n
\r\n
Hello, World!
```

### 4.3 常见状态码

| 状态码 | 含义 |
|-------|------|
| 200 | OK - 成功 |
| 201 | Created - 资源已创建 |
| 204 | No Content - 成功但无响应体 |
| 301 | Moved Permanently - 永久重定向 |
| 302 | Found - 临时重定向 |
| 400 | Bad Request - 请求格式错误 |
| 401 | Unauthorized - 未授权 |
| 403 | Forbidden - 禁止访问 |
| 404 | Not Found - 资源不存在 |
| 500 | Internal Server Error - 服务器错误 |
| 503 | Service Unavailable - 服务不可用 |

### 4.4 常见请求头

- `Host`: 服务器域名（HTTP/1.1必需）
- `Content-Type`: 请求体类型（如 `application/json`）
- `Content-Length`: 请求体字节数
- `User-Agent`: 客户端信息
- `Accept`: 客户端期望的响应类型
- `Connection`: `keep-alive` 或 `close`

### 4.5 常见响应头

- `Content-Type`: 响应体类型
- `Content-Length`: 响应体大小
- `Server`: 服务器信息
- `Date`: 响应时间
- `Cache-Control`: 缓存策略

---

## 5. 设计模式

### 5.1 责任链模式（Middleware）

```cpp
// 中间件链处理请求
HttpResponse execute(const HttpRequest& req, Handler final_handler) {
    size_t index = 0;
    
    std::function<HttpResponse()> next = [&]() -> HttpResponse {
        if (index >= middlewares_.size()) {
            return final_handler(req); // 最终handler
        }
        auto middleware = middlewares_[index++];
        return middleware(req, next); // 递归调用下一个中间件
    };
    
    return next();
}

// 使用示例
auto logger = [](const HttpRequest& req, Next next) {
    std::cout << req.method() << " " << req.path() << '\n';
    auto resp = next(); // 调用下一个中间件/handler
    std::cout << "Response: " << resp.status() << '\n';
    return resp;
};
```

### 5.2 对象池模式

```cpp
template<typename T>
class ObjectPool {
    std::queue<std::unique_ptr<T>> pool_;
    std::mutex mutex_;
    
public:
    std::unique_ptr<T> acquire() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pool_.empty()) {
            return std::make_unique<T>(); // 池空则新建
        }
        auto obj = std::move(pool_.front());
        pool_.pop();
        return obj;
    }
    
    void release(std::unique_ptr<T> obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        pool_.push(std::move(obj)); // 归还到池中
    }
};
```

---

## 6. 构建工具 - CMake

### 6.1 基本结构

```cmake
cmake_minimum_required(VERSION 3.15)
project(HttpServer CXX)

# C++17标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 源文件
file(GLOB_RECURSE SOURCES "src/*.cpp")

# 可执行文件
add_executable(httpserver ${SOURCES})

# 包含目录
target_include_directories(httpserver PRIVATE include)

# 链接库（Windows需要ws2_32）
if(WIN32)
    target_link_libraries(httpserver ws2_32)
endif()
```

### 6.2 构建类型

```cmake
# Debug: 调试符号 + 无优化
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")

# Release: 优化 + 无调试符号
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
```

---

## 7. 参考资源

### 书籍
- 《Effective Modern C++》- Scott Meyers
- 《C++ Concurrency in Action》- Anthony Williams
- 《UNIX网络编程》- W. Richard Stevens

### 在线资源
- [cppreference.com](https://en.cppreference.com/) - C++标准库参考
- [RFC 7230-7235](https://tools.ietf.org/html/rfc7230) - HTTP/1.1规范
- [CMake文档](https://cmake.org/documentation/)

### 工具
- `valgrind` - 内存泄漏检测（Linux）
- `clang-tidy` - 静态分析
- `gdb` / `lldb` - 调试器
