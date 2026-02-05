# Modern C++ HTTP Server Framework

一个现代C++实现的轻量级HTTP服务器框架，旨在学习和实践C++20特性与网络编程。

## ✨ 特性

- 🚀 **C++20标准**：使用concepts、ranges、协程等现代特性
- 🔒 **RAII资源管理**：自动管理资源生命周期，异常安全
- 🧵 **并发支持**：基于线程池的请求处理，预留协程接口
- 🔌 **灵活的中间件系统**：责任链模式，可自定义请求处理流程
- 🛣️ **直观的路由API**：支持路径参数和查询参数
- 🔧 **跨平台**：支持Windows和Linux

## 📚 文档

- [架构设计](doc/architecture.md) - 系统整体架构和设计原则
- [模块设计](doc/modules.md) - 各模块详细设计和API
- [背景知识](doc/background.md) - C++20特性和网络编程基础
- [实现计划](doc/implementation_plan.md) - 分阶段实现指南

## 🚀 快速开始

### 环境要求

- C++20兼容的编译器（GCC 10+, Clang 10+, MSVC 2019+）
- CMake 3.15+

### 构建项目

```bash
# 创建构建目录
mkdir build && cd build

# 配置项目
cmake ..

# 编译
cmake --build .

# 运行示例（实现后）
./bin/simple_server
```

## 📖 实现路径

本项目采用**模块化渐进式实现**，代码由开发者自主完成。

### 推荐实现顺序

1. **Core模块** → 2. **Network模块** → 3. **HTTP模块** → 4. **Router模块** → 5. **Middleware模块** → 6. **Server模块**

详细实现计划和建议见 [implementation_plan.md](doc/implementation_plan.md)

## 🎯 C++20 特性应用

- **Concepts**: 类型约束（如 `Callable`, `Movable`）
- **Ranges**: HTTP header处理、路由匹配
- **Coroutines**: 异步IO（扩展阶段）
- **std::format**: 日志和HTTP响应格式化
- **std::span**: 零拷贝buffer视图
- **三路比较**: 简化比较操作符

## 🎯 设计目标

1. **教学性**：代码清晰，注释详细，适合学习
2. **实用性**：可用于实际项目的轻量级场景
3. **现代性**：展示C++20最佳实践
4. **扩展性**：模块化设计，易于添加新功能

## 📝 项目状态

**当前阶段**：接口设计完成，等待模块实现

- ✅ 项目结构和文档
- ✅ 头文件接口定义
- ✅ CMake构建配置
- ⏳ 模块实现（待开发）

详见 [实现计划](doc/implementation_plan.md)

## 🤝 贡献

欢迎提交Issue和Pull Request！

## 📄 许可证

MIT License

## 📚 参考资源

- [cppreference.com](https://en.cppreference.com/) - C++标准库参考
- [C++20 Features](https://en.cppreference.com/w/cpp/20) - C++20新特性
- [RFC 7230](https://tools.ietf.org/html/rfc7230) - HTTP/1.1规范
- [Effective Modern C++](https://www.oreilly.com/library/view/effective-modern-c/9781491908419/) - Scott Meyers

---

**注意**：这是一个学习项目，不建议直接用于生产环境。对于生产级HTTP服务器，请考虑使用成熟的库如Boost.Beast或Poco。
