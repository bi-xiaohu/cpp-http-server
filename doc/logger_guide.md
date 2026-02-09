# Logger 模块使用指南

Logger 模块封装了 spdlog 库，提供统一的日志记录接口。

## 模块概览

**模块名称**：`httpserver.logger`  
**依赖**：spdlog (通过 vcpkg 或 MSYS2 安装)  
**接口文件**：`modules/logger/logger.cppm`  
**实现文件**：`src/logger/logger.cpp`

---

## 核心设计

### Logger 单例模式

```cpp
auto& logger = Logger::instance();  // 获取全局唯一实例
```

**为什么用单例？**
- 全局统一配置（日志级别、输出目标）
- 避免多个 logger 实例导致的竞争
- 简化使用（无需传递 logger 对象）

---

## 快速开始

### 1. 基本使用

```cpp
import httpserver.logger;

int main() {
    using namespace httpserver::logger;
    
    // 初始化日志系统
    Logger::instance().init("myapp", LogLevel::Info, true, "");
    
    // 记录日志
    LOG_INFO("Server started on port {}", 8080);
    LOG_DEBUG("Connection from {}", client_ip);
    LOG_ERROR("Failed to bind: {}", error_msg);
    
    return 0;
}
```

### 2. 日志级别

```cpp
enum class LogLevel {
    Trace,      // 最详细，调试时使用
    Debug,      // 开发调试信息
    Info,       // 正常运行信息（默认）
    Warn,       // 警告信息
    Error,      // 错误但可恢复
    Critical    // 严重错误，需要立即关注
};
```

**示例**：
```cpp
LOG_TRACE("Entering function foo()");           // 函数入口
LOG_DEBUG("Variable x = {}", x);                // 变量值
LOG_INFO("Request processed in {}ms", elapsed); // 正常操作
LOG_WARN("Connection timeout, retrying...");    // 可恢复警告
LOG_ERROR("Failed to open file: {}", path);     // 错误
LOG_CRITICAL("Out of memory!");                 // 严重错误
```

---

## API 参考

### Logger::init()

初始化日志系统（程序启动时调用一次）。

```cpp
void init(
    const std::string& name = "httpserver",  // 日志器名称
    LogLevel level = LogLevel::Info,         // 最低输出级别
    bool console = true,                     // 是否输出到控制台
    const std::string& file_path = ""        // 日志文件路径（可选）
);
```

**示例**：
```cpp
// 仅控制台输出
Logger::instance().init("myapp", LogLevel::Debug, true, "");

// 同时输出到控制台和文件
Logger::instance().init("myapp", LogLevel::Info, true, "server.log");

// 仅输出到文件
Logger::instance().init("myapp", LogLevel::Warn, false, "errors.log");
```

---

### Logger::set_level()

动态修改日志级别（运行时调用）。

```cpp
void set_level(LogLevel level);
```

**示例**：
```cpp
// 启动时用 Info 级别
Logger::instance().init("app", LogLevel::Info);

// 遇到问题时临时启用 Debug
Logger::instance().set_level(LogLevel::Debug);

// 问题解决后恢复 Info
Logger::instance().set_level(LogLevel::Info);
```

---

### 日志记录方法

#### 方法 API（不推荐）
```cpp
Logger::instance().info("Message: {}", value);
Logger::instance().debug("Debug: {}", data);
Logger::instance().error("Error: {}", err);
```

#### 宏 API（推荐）
```cpp
LOG_INFO("Message: {}", value);
LOG_DEBUG("Debug: {}", data);
LOG_ERROR("Error: {}", err);
```

**为什么推荐宏？**
- 更简洁
- 未来可以扩展（如自动添加文件名、行号）
- 与 spdlog 风格一致

---

### Logger::flush()

立即刷新日志缓冲区到磁盘（程序退出前调用）。

```cpp
void flush();
```

**示例**：
```cpp
int main() {
    Logger::instance().init("app");
    
    LOG_INFO("Program started");
    // ... 程序逻辑
    
    Logger::instance().flush();  // 确保日志写入磁盘
    return 0;
}
```

---

## 格式化语法

使用 spdlog 的 fmt 格式化语法（类似 Python 的 `format`）。

### 基本占位符
```cpp
LOG_INFO("Hello {}!", "World");              // Hello World!
LOG_INFO("Number: {}", 42);                  // Number: 42
LOG_INFO("Float: {}", 3.14);                 // Float: 3.14
LOG_INFO("Bool: {}", true);                  // Bool: true
```

### 多个参数
```cpp
LOG_INFO("Port: {}, Workers: {}", 8080, 4);  
// Port: 8080, Workers: 4

LOG_INFO("{} + {} = {}", 1, 2, 3);           
// 1 + 2 = 3
```

### 指定位置
```cpp
LOG_INFO("{1} before {0}", "first", "second");  
// second before first
```

### 格式控制
```cpp
LOG_INFO("Hex: {:x}", 255);                  // Hex: ff
LOG_INFO("Binary: {:b}", 42);                // Binary: 101010
LOG_INFO("Float: {:.2f}", 3.14159);          // Float: 3.14
LOG_INFO("Padded: {:05d}", 42);              // Padded: 00042
```

---

## 使用场景

### HTTP Server 中的典型用法

#### 1. 服务器启动
```cpp
auto& logger = Logger::instance();
logger.init("httpserver", LogLevel::Info, true, "server.log");

LOG_INFO("HTTP Server starting...");
LOG_INFO("Listening on {}:{}", host, port);
LOG_INFO("Worker threads: {}", num_workers);
```

#### 2. 请求处理
```cpp
LOG_DEBUG("Received request: {} {}", method, path);
LOG_DEBUG("Headers: {}", headers.size());

if (route_not_found) {
    LOG_WARN("404 Not Found: {}", path);
}

LOG_INFO("{} {} {} {}ms", method, path, status, elapsed);
```

#### 3. 错误处理
```cpp
if (bind_failed) {
    LOG_ERROR("Failed to bind socket: {}", error);
    return;
}

if (accept_error) {
    LOG_WARN("Accept failed: {}, retrying...", error);
}

if (critical_error) {
    LOG_CRITICAL("Fatal error: {}", error);
    logger.flush();
    std::exit(1);
}
```

#### 4. 性能监控
```cpp
auto start = std::chrono::steady_clock::now();
// ... 处理请求
auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now() - start
).count();

LOG_DEBUG("Request processed in {}ms", elapsed);

if (elapsed > 1000) {
    LOG_WARN("Slow request: {}ms for {}", elapsed, path);
}
```

---

## 日志格式

### 控制台输出格式
```
[2026-02-09 14:30:45.123] [info] [httpserver] Server started on port 8080
[2026-02-09 14:30:45.456] [warn] [httpserver] Connection timeout, retrying...
```

**格式说明**：
- `[时间戳]` - 精确到毫秒
- `[级别]` - 日志级别（带颜色）
- `[名称]` - 日志器名称
- 消息内容

### 文件输出格式
```
[2026-02-09 14:30:45.123] [info] [httpserver] Server started on port 8080
[2026-02-09 14:30:45.456] [warn] [httpserver] Connection timeout, retrying...
```

**与控制台区别**：
- 无颜色代码
- 便于日志分析工具处理

---

## 最佳实践

### 1. 初始化时机
```cpp
int main() {
    // ✅ 在 main 函数开始处初始化
    Logger::instance().init("app", LogLevel::Info, true, "app.log");
    
    // 现在可以使用日志
    LOG_INFO("Application started");
}
```

### 2. 日志级别选择

| 级别 | 使用场景 | 示例 |
|------|---------|------|
| **Trace** | 详细调试（函数调用） | 进入/退出函数 |
| **Debug** | 开发调试（变量值） | 请求参数、中间状态 |
| **Info** | 正常运行信息 | 服务器启动、请求完成 |
| **Warn** | 可恢复的异常 | 连接超时、重试 |
| **Error** | 错误但继续运行 | 文件打开失败 |
| **Critical** | 严重错误需终止 | 内存不足、配置错误 |

### 3. 避免性能影响
```cpp
// ❌ 不推荐：总是计算复杂表达式
LOG_DEBUG("Data: {}", expensive_computation());

// ✅ 推荐：只在 Debug 级别启用时计算
if (logger.is_debug_enabled()) {  // 假设有此方法
    LOG_DEBUG("Data: {}", expensive_computation());
}
```

### 4. 敏感信息保护
```cpp
// ❌ 不要记录密码、密钥
LOG_DEBUG("Password: {}", password);

// ✅ 记录脱敏信息
LOG_DEBUG("User authenticated: {}", username);
```

---

## 注意事项

1. **单例生命周期**：Logger 在程序退出时自动销毁
2. **线程安全**：spdlog 保证多线程安全
3. **性能开销**：异步日志几乎无开销（可选配置）
4. **文件轮转**：需要时可配置日志文件大小限制（扩展功能）

---

## 扩展阅读

- [spdlog 官方文档](https://github.com/gabime/spdlog)
- [fmt 格式化语法](https://fmt.dev/latest/syntax.html)
- [日志级别最佳实践](https://stackoverflow.com/questions/2031163/when-to-use-the-different-log-levels)
