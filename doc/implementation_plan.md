# 实现计划

本文档提供模块化实现的清晰路径和检查清单。

> **详细实现指南**：参见 [implementation_guide.md](implementation_guide.md)

---

## 📊 当前状态

### ✅ 已完成
- [x] 项目结构搭建
- [x] 文档编写（架构、模块、背景知识、实现指南）
- [x] 头文件接口定义（7个核心头文件）
- [x] CMake构建配置（C++20）
- [x] Git仓库初始化

### ⏳ 待实现
所有模块实现代码（.cpp文件）由开发者自主完成。

---

## 🗺️ 实现路线图

### 依赖关系
```
┌─────────┐
│  Core   │ (无依赖)
└────┬────┘
     │
┌────▼────┐
│ Network │ (依赖 Core)
└────┬────┘
     │
┌────▼────┐
│  HTTP   │ (依赖 Core + Network)
└────┬────┘
     │
     ├─────────┬─────────┐
     ▼         ▼         ▼
┌────────┐ ┌──────────┐ ┌────────┐
│ Router │ │Middleware│ │ Server │
└────────┘ └──────────┘ └────────┘
```

### 推荐实现顺序

#### 阶段一：基础层（2-3天）
1. **Core模块** - `src/core/`
   - [ ] `buffer.cpp` - Buffer类实现
   - [ ] `string_utils.cpp` - trim, to_lower等
   - [ ] 单元测试：`tests/test_core.cpp`

2. **Network模块** - `src/net/`
   - [ ] `network_init.cpp` - WSAStartup (Windows)
   - [ ] `socket.cpp` - Socket RAII封装
   - [ ] `tcp_listener.cpp` - 监听器
   - [ ] `tcp_connection.cpp` - 连接管理（read_line重点）
   - [ ] `thread_pool.cpp` - 线程池
   - [ ] 单元测试：`tests/test_network.cpp`

#### 阶段二：协议层（3-4天）
3. **HTTP模块** - `src/http/`
   - [ ] `http_method.cpp` - 枚举转换
   - [ ] `http_request.cpp` - 请求类（getter实现）
   - [ ] `http_response.cpp` - 响应构建器（链式调用）
   - [ ] `http_parser.cpp` - **核心难点**：解析请求行/headers/body
   - [ ] 单元测试：`tests/test_http.cpp`

#### 阶段三：应用层（2-3天）
4. **Router模块** - `src/router/`
   - [ ] `route.cpp` - 路径参数正则转换
   - [ ] `router.cpp` - 路由匹配逻辑
   - [ ] 单元测试：`tests/test_router.cpp`

5. **Middleware模块** - `src/middleware/`
   - [ ] `middleware_chain.cpp` - 责任链执行
   - [ ] `logger.cpp` - 日志中间件
   - [ ] `cors.cpp` - CORS中间件

6. **Server模块** - `src/server/`
   - [ ] `http_server.cpp` - 主循环、连接分发
   - [ ] 集成测试：启动服务器，curl测试

---

## 🎯 每个模块的目标

### Core模块
**目标**：提供基础工具，无业务逻辑

**关键点**：
- Buffer动态扩容策略（2倍增长）
- 移动语义正确实现（noexcept）
- 字符串处理高效（考虑string_view）

**验收**：
```cpp
Buffer buf(16);
buf.append("Hello World");
buf.consume(6);
assert(buf.size() == 5);
```

---

### Network模块
**目标**：跨平台socket抽象 + 线程池

**关键点**：
- Windows/Linux平台差异处理
- RAII确保socket自动关闭
- read_line处理\r\n边界情况
- 线程池安全关闭（stop + join）

**验收**：
```bash
# 编译后测试
./test_network
# 应该能创建socket、bind、listen、accept
```

---

### HTTP模块
**目标**：HTTP/1.1协议实现

**关键点**：
- 解析健壮性（处理格式错误）
- Header大小写不敏感
- Content-Length正确处理body
- 响应自动添加Content-Length

**验收**：
```cpp
// 能解析标准HTTP请求
auto result = HttpParser::parse(conn);
assert(result.is_ok());
assert(result.value().method() == HttpMethod::GET);
```

---

### Router模块
**目标**：路径匹配 + 参数提取

**关键点**：
- :param语法转正则
- 正确提取参数值
- 匹配顺序（先注册先匹配）

**验收**：
```cpp
router.get("/users/:id", handler);
auto req = make_request("GET", "/users/123");
auto match = router.match(req);
assert(match.has_value());
assert(req.path_param("id") == "123");
```

---

### Middleware模块
**目标**：责任链模式实现

**关键点**：
- Next函数递归调用
- 中间件执行顺序
- 允许短路（不调用next）

**验收**：
```cpp
server.use(logger_middleware());
server.use(cors_middleware());
server.get("/", handler);
// 请求应经过 logger -> cors -> handler
```

---

### Server模块
**目标**：组装所有组件，提供完整服务

**关键点**：
- 优雅的启动/停止
- 异常处理（返回500）
- 线程池正确分发任务

**验收**：
```bash
# 启动服务器
./bin/simple_server &

# 测试
curl http://localhost:8080/
# 应返回响应

# 停止
kill <pid>
```

---

## 🧪 测试策略

### 单元测试
每个模块实现后，立即编写测试：

```
tests/
├── test_core.cpp        # Core模块
├── test_network.cpp     # Network模块
├── test_http.cpp        # HTTP模块
└── test_router.cpp      # Router模块
```

测试模板：
```cpp
#include "httpserver/core.hpp"
#include <cassert>
#include <iostream>

void test_buffer() {
    // 测试逻辑
    assert(condition);
    std::cout << "✓ Buffer test passed\n";
}

int main() {
    test_buffer();
    // ... 更多测试
    std::cout << "All tests passed!\n";
    return 0;
}
```

### 集成测试
使用curl测试完整流程：

```bash
# GET请求
curl http://localhost:8080/

# 路径参数
curl http://localhost:8080/users/123

# POST请求
curl -X POST -d "data" http://localhost:8080/echo

# 自定义Header
curl -H "X-Test: value" http://localhost:8080/
```

### 性能测试
使用wrk或ab：

```bash
# 安装wrk
# Linux: apt install wrk
# macOS: brew install wrk

# 测试并发
wrk -t4 -c100 -d30s http://localhost:8080/
```

---

## ⚠️ 实现注意事项

### 跨平台兼容
- 使用 `#ifdef _WIN32` 区分平台
- Socket类型：`socket_t`（而非int）
- 错误码：Windows用`WSAGetLastError()`, Linux用`errno`

### 资源管理
- 所有资源类禁止拷贝（`= delete`）
- 实现移动语义（标记`noexcept`）
- 析构函数调用close/cleanup

### 错误处理
- 网络操作返回`Result<T>`（不抛异常）
- 用户handler异常捕获并返回500
- 解析错误返回400

### 性能优化
- 避免不必要的拷贝（用`std::move`）
- Buffer预分配（减少realloc）
- 使用`string_view`查看数据（不拷贝）

---

## 🚀 C++20 特性应用

### 当前已用
- `std::optional` - 可选值
- `std::unique_ptr` - 独占所有权
- `std::function` - 回调
- Lambda表达式

### 可以增强
- **Concepts** - 约束Handler类型
- **Ranges** - 处理headers/路由
- **std::format** - 替代ostringstream
- **std::span** - 零拷贝buffer视图
- **Coroutines** - 异步IO（扩展阶段）

---

## 📚 参考资源

### 学习材料
- `doc/background.md` - C++20特性详解
- `doc/architecture.md` - 架构设计原理
- `doc/modules.md` - API详细规范
- `doc/implementation_guide.md` - **逐模块实现指南**

### 外部参考
- [Crow](https://github.com/CrowCpp/Crow) - 轻量级HTTP框架
- [httplib](https://github.com/yhirose/cpp-httplib) - 单头文件库
- [Boost.Beast](https://www.boost.org/doc/libs/release/libs/beast/) - 企业级实现

---

## ✅ 里程碑检查

### Milestone 1: 基础通信（Core + Network）
- [ ] Buffer工作正常
- [ ] Socket能创建、bind、listen、accept
- [ ] 能收发数据

### Milestone 2: HTTP协议（HTTP模块）
- [ ] 能解析GET请求
- [ ] 能解析POST请求（带body）
- [ ] 能生成正确的HTTP响应

### Milestone 3: 路由系统（Router模块）
- [ ] 路径参数提取正确
- [ ] 能匹配静态路径
- [ ] 能匹配动态路径

### Milestone 4: 完整服务器（Middleware + Server）
- [ ] 中间件链正常执行
- [ ] 能处理并发请求
- [ ] curl测试全部通过

### Milestone 5: 优化与扩展
- [ ] 内存无泄漏（valgrind检查）
- [ ] 性能测试达标（wrk）
- [ ] 代码注释完善

---

**开始实现吧！** 从 Core 模块的 `src/core/buffer.cpp` 开始！

