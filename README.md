# Modern C++ HTTP Server Framework

一个使用**C++20 Modules**实现的现代HTTP服务器框架，旨在学习和实践C++20最新特性与网络编程。

## 技术特性

- **C++20 Modules**: 使用最新的模块系统组织代码
- **现代C++**: 智能指针、移动语义、RAII、concepts
- **异步I/O**: 基于epoll/kqueue/IOCP的事件驱动架构
- **中间件系统**: 灵活的请求处理管道
- **跨平台**: 支持Linux、macOS、Windows (MSVC/MinGW64)
- **结构化日志**: 集成spdlog高性能日志库
- **测试驱动**: 使用Catch2测试框架

## 文档

- [实现日志](doc/implementation_log.md) - 开发进度和学习记录
- [Logger 使用指南](doc/logger_guide.md) - 日志模块详细使用文档
- [MSYS2包管理配置](doc/msys2_setup.md) - MSYS2安装依赖指南（MinGW用户推荐）
- [vcpkg包管理配置](doc/vcpkg_setup.md) - vcpkg依赖安装和配置
- [C++20 Modules指南](doc/modules_guide.md) - Module系统使用说明
- [架构设计](doc/architecture.md) - 系统整体架构和设计原则
- [模块设计](doc/modules.md) - 各模块详细设计和API
- [背景知识](doc/background.md) - C++20特性和网络编程基础
- [实现指南](doc/implementation_guide.md) - 分阶段实现详细指导
- [实现计划](doc/implementation_plan.md) - 分阶段实现清单

## 快速开始

### 环境要求

- **C++20兼容的编译器**：
  - GCC 11+ (推荐 13+)
  - Clang 16+ (推荐 17+)
  - MSVC 2022+
  - MinGW-w64 GCC 11+
- **CMake 3.28+** （必需，用于modules支持）
- **包管理器**：vcpkg 或 MSYS2（二选一）

### 方式一：使用MSYS2（MinGW用户推荐）

```bash
# 安装MSYS2后，在MSYS2 MinGW 64-bit终端中执行
pacman -S mingw-w64-x86_64-{gcc,cmake,ninja,pkg-config,spdlog,catch}

# 构建项目
mkdir build && cd build
cmake -G Ninja ..
cmake --build .
```

详细配置请参考 [doc/msys2_setup.md](doc/msys2_setup.md)。

### 方式二：使用vcpkg（跨平台）

```bash
# Windows
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
set VCPKG_ROOT=C:\vcpkg

# Linux/macOS
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg

# 构建项目
mkdir build && cd build
cmake ..  # vcpkg自动安装依赖
cmake --build .
```

详细配置请参考 [doc/vcpkg_setup.md](doc/vcpkg_setup.md)。

## 实现路径

本项目采用**C++20 Modules模块化设计**，代码由开发者自主完成。

### 模块结构

```
modules/                # 模块接口 (.cppm)
├── core/core.cppm     # export module httpserver.core
├── logger/logger.cppm # export module httpserver.logger (spdlog封装)
├── net/net.cppm       # export module httpserver.net
├── http/http.cppm     # export module httpserver.http
├── router/router.cppm
├── middleware/middleware.cppm
└── server/server.cppm

src/                    # 模块实现 (.cpp)
├── core/              # Buffer, Result实现
├── logger/            # Logger实现
├── net/               # Socket, TcpConnection实现
├── http/              # 请求解析, 响应构建
└── ...
```

### 推荐实现顺序

1. **Core模块** → 2. **Logger模块** → 3. **Network模块** → 4. **HTTP模块** → 5. **Router模块** → 6. **Middleware模块** → 7. **Server模块**

详细实现计划和建议见 [implementation_plan.md](doc/implementation_plan.md)

### 使用示例

```cpp
// main.cpp
import httpserver.server;  // 导入服务器模块

int main() {
    using namespace httpserver;
    
    server::HttpServer server(8080);
    
    // 添加路由
    server.get("/", [](const auto& req) {
        return http::HttpResponse()
            .status(200)
            .body("Hello, C++20 Modules!");
    });
    
    server.run();
}
```

## C++20特性应用

- **Modules**: 模块系统组织代码，替代头文件
- **Concepts**: 类型约束（如 `Callable`, `Movable`）
- **Ranges**: HTTP header处理、路由匹配
- **Coroutines**: 异步IO（扩展阶段）
- **std::format**: 日志和HTTP响应格式化（如编译器支持）
- **std::span**: 零拷贝buffer视图
- **三路比较**: 简化比较操作符

## 设计目标

1. **教学性**：代码清晰，注释详细，适合学习
2. **实用性**：可用于实际项目的轻量级场景
3. **现代性**：展示C++20最佳实践
4. **扩展性**：模块化设计，易于添加新功能

## 项目状态

**当前阶段**：Module接口定义完成，等待实现

- ✅ C++20 Modules接口（6个模块）
- ✅ 项目结构和文档
- ✅ CMake构建配置（支持modules）
- ⏳ 模块实现（待开发）

详见 [实现计划](doc/implementation_plan.md) 和 [Modules指南](doc/modules_guide.md)

## 贡献

欢迎提交Issue和Pull Request！

## 许可证

MIT License

## 参考资源

- [C++20 Modules - cppreference](https://en.cppreference.com/w/cpp/language/modules)
- [C++20 Features](https://en.cppreference.com/w/cpp/20) - C++20新特性
- [RFC 7230](https://tools.ietf.org/html/rfc7230) - HTTP/1.1规范
- [CMake C++20 Modules](https://www.kitware.com/import-cmake-c20-modules/) - CMake模块支持

---

**注意**：这是一个学习项目，不建议直接用于生产环境。对于生产级HTTP服务器，请考虑使用成熟的库如Boost.Beast或Poco。
