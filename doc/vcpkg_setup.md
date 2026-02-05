# vcpkg包管理配置指南

本项目使用**vcpkg**管理第三方依赖，包括：
- **spdlog**: 高性能日志库
- **Catch2**: 现代C++测试框架

## 🚀 快速开始

### 1. 安装vcpkg

#### Windows (MinGW64/MSVC)

```powershell
# 克隆vcpkg仓库
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg

# 运行引导脚本
.\bootstrap-vcpkg.bat

# 设置环境变量（推荐添加到系统环境变量）
$env:VCPKG_ROOT = "C:\vcpkg"
$env:PATH += ";C:\vcpkg"
```

#### Linux/macOS

```bash
# 克隆vcpkg仓库
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
cd ~/vcpkg

# 运行引导脚本
./bootstrap-vcpkg.sh

# 设置环境变量（添加到 ~/.bashrc 或 ~/.zshrc）
export VCPKG_ROOT=~/vcpkg
export PATH=$VCPKG_ROOT:$PATH
```

### 2. 安装项目依赖

vcpkg会自动读取`vcpkg.json`并安装依赖：

```bash
cd cpp-http-server
mkdir build && cd build

# CMake会自动通过vcpkg安装依赖
cmake ..

# 或者手动安装
vcpkg install
```

### 3. 构建项目

```bash
# 在build目录下
cmake --build .

# 运行测试
ctest
```

## 📦 依赖说明

### spdlog (日志库)

- **版本**: 自动获取最新稳定版
- **用途**: 
  - 结构化日志输出
  - 多级别日志（trace/debug/info/warn/error/critical）
  - 支持控制台和文件输出
  - 高性能异步日志

**使用示例**:
```cpp
import httpserver.logger;

auto& logger = Logger::instance();
logger.init("myapp", LogLevel::Debug, true, "server.log");
logger.info("Server started on port {}", 8080);
```

### Catch2 (测试框架)

- **版本**: v3.x (需要C++14+)
- **用途**:
  - BDD风格单元测试
  - 丰富的断言宏
  - 测试用例自动发现
  - 内置测试覆盖率支持

**使用示例**:
```cpp
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Buffer operations", "[buffer]") {
    Buffer buf(10);
    REQUIRE(buf.readable_bytes() == 0);
}
```

## 🔧 vcpkg.json说明

项目根目录的`vcpkg.json`定义了依赖清单：

```json
{
  "name": "httpserver",
  "version": "0.1.0",
  "dependencies": [
    "spdlog",    // 日志库
    "catch2"     // 测试框架
  ]
}
```

添加新依赖时，编辑此文件并重新运行`cmake ..`。

## 🎯 针对MinGW64的特殊配置

### Triplet配置

MinGW64用户需要指定triplet：

```bash
# 32位MinGW
cmake .. -DVCPKG_TARGET_TRIPLET=x86-mingw-static

# 64位MinGW（推荐）
cmake .. -DVCPKG_TARGET_TRIPLET=x64-mingw-static

# 动态链接版本
cmake .. -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic
```

### 静态链接 vs 动态链接

**静态链接** (推荐)：
- 优点：单个可执行文件，无需DLL
- 缺点：文件较大
- Triplet: `x64-mingw-static`

**动态链接**：
- 优点：文件较小
- 缺点：需要携带DLL
- Triplet: `x64-mingw-dynamic`

## 🛠️ 常见问题

### Q1: vcpkg安装依赖很慢

**A**: 使用国内镜像（可选）：
```bash
# 设置vcpkg二进制缓存
export VCPKG_BINARY_SOURCES="clear;default,readwrite"

# 或使用阿里云镜像
export VCPKG_DOWNLOADS_MIRROR=https://mirrors.aliyun.com/vcpkg
```

### Q2: CMake找不到vcpkg

**A**: 确保设置了`VCPKG_ROOT`环境变量：
```bash
# Windows PowerShell
$env:VCPKG_ROOT = "C:\vcpkg"

# Linux/macOS
export VCPKG_ROOT=~/vcpkg
```

或在CMake命令中显式指定：
```bash
cmake .. -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```

### Q3: MinGW编译spdlog报错

**A**: 确保使用MinGW-w64 GCC 11+：
```bash
g++ --version  # 应该显示 11.0 或更高

# 如果版本过低，更新MinGW-w64
```

### Q4: 测试找不到Catch2

**A**: 确保vcpkg.json中的catch2版本正确：
```json
"dependencies": [
  {
    "name": "catch2",
    "version>=": "3.0.0"
  }
]
```

## 📚 vcpkg常用命令

```bash
# 搜索包
vcpkg search spdlog

# 查看包信息
vcpkg info spdlog

# 列出已安装的包
vcpkg list

# 更新vcpkg本身
git pull
./bootstrap-vcpkg.sh  # 或 .bat

# 更新所有包
vcpkg upgrade --no-dry-run

# 移除包
vcpkg remove spdlog

# 清理缓存
vcpkg remove --outdated
```

## 🔗 参考资源

- [vcpkg官方文档](https://vcpkg.io/en/getting-started.html)
- [spdlog GitHub](https://github.com/gabime/spdlog)
- [Catch2 文档](https://github.com/catchorg/Catch2)
- [CMake vcpkg集成](https://learn.microsoft.com/en-us/vcpkg/users/buildsystems/cmake-integration)

## ⚙️ 集成到IDE

### Visual Studio Code

安装CMake Tools扩展，并在`.vscode/settings.json`中添加：

```json
{
  "cmake.configureSettings": {
    "CMAKE_TOOLCHAIN_FILE": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
  }
}
```

### Visual Studio 2022

vcpkg自动集成到VS 2022：

```bash
vcpkg integrate install
```

### CLion

在CMake选项中添加：

```
-DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```
