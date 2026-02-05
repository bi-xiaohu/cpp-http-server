# 架构设计文档

## 1. 总体架构

本项目采用分层架构设计，从底层到上层分为以下几层：

```
┌─────────────────────────────────────────┐
│     Application Layer (应用层)          │
│   (路由处理、中间件、业务逻辑)            │
└─────────────────────────────────────────┘
                  ↓↑
┌─────────────────────────────────────────┐
│     HTTP Protocol Layer (协议层)        │
│   (请求解析、响应构建、HTTP状态管理)      │
└─────────────────────────────────────────┘
                  ↓↑
┌─────────────────────────────────────────┐
│     Network Layer (网络层)              │
│   (TCP连接管理、IO多路复用、线程池)       │
└─────────────────────────────────────────┘
                  ↓↑
┌─────────────────────────────────────────┐
│     System Layer (系统层)               │
│   (Socket、文件IO、系统调用封装)          │
└─────────────────────────────────────────┘
```

## 2. 核心设计原则

### 2.1 RAII (Resource Acquisition Is Initialization)
- 所有资源（socket、文件句柄、内存）通过智能指针和对象生命周期管理
- 确保异常安全，无资源泄漏

### 2.2 零拷贝与移动语义
- 使用 `std::move` 避免不必要的数据拷贝
- 请求/响应对象支持移动构造和移动赋值

### 2.3 类型安全
- 使用强类型封装（如 `HttpMethod` 枚举类而非字符串）
- 利用 `std::optional` 表示可选值
- 使用 `std::variant` 处理多态情况

### 2.4 现代并发
- 基于线程池的任务调度
- 使用 `std::future` / `std::promise` 实现异步操作
- 后续可扩展为协程（C++20）

## 3. 关键组件交互流程

### 3.1 请求处理流程

```
Client Request
    ↓
[TcpListener] 监听连接
    ↓
[ConnectionHandler] 接受连接 → 分配到线程池
    ↓
[HttpParser] 解析HTTP请求
    ↓
[Router] 匹配路由
    ↓
[Middleware Chain] 中间件链处理
    ↓
[Handler] 业务处理函数
    ↓
[HttpResponse] 构建响应
    ↓
[TcpConnection] 发送响应
    ↓
Client Response
```

### 3.2 生命周期管理

```cpp
// 示例：连接对象生命周期
std::unique_ptr<TcpConnection> conn; // 自动管理socket生命周期
{
    auto conn = listener.accept(); // 接受连接
    processRequest(std::move(conn)); // 移动所有权
} // conn在作用域结束时自动关闭socket
```

## 4. 扩展性设计

### 4.1 插件式中间件
- 中间件采用责任链模式
- 支持动态注册和组合

### 4.2 可配置的线程模型
- 单线程（调试用）
- 固定线程池
- 动态扩缩容线程池

### 4.3 协议扩展
- 核心设计支持 HTTP/1.1
- 预留 HTTP/2、WebSocket 扩展接口

## 5. 性能考虑

### 5.1 内存管理
- 使用内存池减少频繁分配
- 对象复用（如响应缓冲区）

### 5.2 IO策略
- 支持阻塞IO（简单实现）
- 预留非阻塞IO接口（epoll/IOCP）

### 5.3 零拷贝
- 静态文件服务使用 `sendfile`（Linux）或 `TransmitFile`（Windows）
- HTTP body 使用 `std::string_view` 避免拷贝

## 6. 错误处理策略

- 网络错误：返回 `std::expected` 或抛出自定义异常
- 解析错误：返回 400 Bad Request
- 业务错误：由handler决定响应码
- 系统错误：记录日志，返回 500 Internal Server Error
