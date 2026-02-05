# C++20 Modules使用说明

本项目使用**C++20 Modules**而非传统头文件组织代码。

## 📁 项目结构

```
modules/              # 模块接口文件（.cppm）
├── core/
│   └── core.cppm    # export module httpserver.core
├── net/
│   └── net.cppm     # export module httpserver.net
├── http/
│   └── http.cppm    # export module httpserver.http
├── router/
│   └── router.cppm  # export module httpserver.router
├── middleware/
│   └── middleware.cppm
└── server/
    └── server.cppm

src/                  # 模块实现文件（.cpp）
├── core/
│   ├── buffer.cpp
│   └── string_utils.cpp
├── net/
│   ├── socket.cpp
│   └── tcp_connection.cpp
└── ...
```

## 🔧 构建要求

### 编译器版本
- **GCC**: 11+ (推荐13+以获得完整支持)
- **Clang**: 16+ (推荐17+)
- **MSVC**: Visual Studio 2022 (17.0+)

### CMake版本
- **CMake**: 3.28+ (必需，用于C++20 modules支持)

## 📝 Module语法

### 模块接口文件（.cppm）

```cpp
// core.cppm
export module httpserver.core;  // 声明模块

import <memory>;  // 导入标准库
import <string>;

export namespace httpserver::core {  // 导出命名空间
    class Buffer { ... };            // 所有内容自动导出
}
```

### 实现文件（.cpp）

```cpp
// buffer.cpp
module httpserver.core;  // 实现此模块（无export）

import <memory>;

namespace httpserver::core {
    Buffer::Buffer(size_t capacity) { ... }  // 实现
}
```

### 使用模块

```cpp
// main.cpp
import httpserver.server;  // 导入服务器模块

int main() {
    httpserver::server::HttpServer server(8080);
    server.run();
}
```

## 🎯 Module依赖关系

模块必须按依赖顺序编译：

```
httpserver.core (无依赖)
    ↓
httpserver.net (import httpserver.core)
    ↓
httpserver.http (import httpserver.core, httpserver.net)
    ↓
httpserver.router (import httpserver.http)
httpserver.middleware (import httpserver.http, httpserver.router)
    ↓
httpserver.server (import 所有模块)
```

CMakeLists.txt已配置正确的依赖顺序。

## 🚀 构建命令

```bash
# 1. 确保CMake版本足够
cmake --version  # 应该 >= 3.28

# 2. 配置项目
mkdir build && cd build
cmake ..

# 3. 编译
cmake --build .

# 4. 运行（实现后）
./bin/simple_server
```

## 📖 Module优势

相比传统头文件：

1. **更快的编译速度**: 模块只编译一次，不像头文件每次包含都重新解析
2. **真正的封装**: 只有export的符号可见，实现细节完全隐藏
3. **无宏污染**: 模块内的宏不会影响外部
4. **顺序无关**: 不需要手动管理#include顺序
5. **更好的工具支持**: IDE能更准确地理解代码结构

## ⚠️ 注意事项

### 标准库导入

C++20标准库有两种导入方式：

```cpp
// 方式1：模块化标准库（推荐，但编译器支持不完整）
import std;

// 方式2：传统头文件（当前使用）
import <memory>;
import <string>;
import <vector>;
```

目前使用方式2，因为编译器对`import std`支持尚不完善。

### 平台相关头文件

对于平台相关的C头文件（如`<winsock2.h>`），仍需使用`#include`：

```cpp
// net.cppm
export module httpserver.net;

#ifdef _WIN32
    #include <winsock2.h>  // 不能用import
#endif
```

### 模块文件扩展名

不同编译器约定不同：
- **Clang**: `.cppm` 或 `.cxxm`
- **MSVC**: `.ixx` 
- **GCC**: `.cppm` 或 `.cpp`（通过编译选项区分）

本项目统一使用 `.cppm`。

## 🔍 调试模块

### 查看模块依赖

```bash
# GCC
g++ -std=c++20 -fmodules-ts -E -fdeps-format=p1689r5 core.cppm

# Clang
clang++ -std=c++20 -E -Xclang -fdeps-format=p1689r5 core.cppm
```

### 编译单个模块

```bash
# Clang
clang++ -std=c++20 -fmodules-ts -c core.cppm -o core.o

# MSVC
cl /std:c++20 /experimental:module /c core.cppm
```

## 📚 参考资源

- [C++20 Modules - cppreference](https://en.cppreference.com/w/cpp/language/modules)
- [CMake C++20 Modules Support](https://www.kitware.com/import-cmake-c20-modules/)
- [GCC Modules Documentation](https://gcc.gnu.org/onlinedocs/gcc/C_002b_002b-Modules.html)
