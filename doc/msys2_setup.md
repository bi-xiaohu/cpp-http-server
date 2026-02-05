# MSYS2包管理器配置指南

本项目支持使用**MSYS2**的pacman包管理器安装依赖，作为vcpkg的替代方案。

## 安装MSYS2

### 下载安装

1. 访问 [MSYS2官网](https://www.msys2.org/) 下载安装器
2. 运行安装器，推荐安装到 `C:\msys64`
3. 完成后打开 **MSYS2 MinGW 64-bit** 终端

### 更新系统

```bash
# 更新包数据库和核心包
pacman -Syu

# 如果提示需要关闭窗口，关闭后重新打开终端，再次运行
pacman -Su
```

## 安装项目依赖

### 必需依赖

```bash
# 安装编译工具链
pacman -S mingw-w64-x86_64-gcc
pacman -S mingw-w64-x86_64-cmake
pacman -S mingw-w64-x86_64-ninja
pacman -S mingw-w64-x86_64-pkg-config

# 安装项目依赖库
pacman -S mingw-w64-x86_64-spdlog      # 日志库
pacman -S mingw-w64-x86_64-catch       # 测试框架（Catch2）
```

### 一键安装

```bash
pacman -S mingw-w64-x86_64-{gcc,cmake,ninja,pkg-config,spdlog,catch}
```

## 构建项目

### 设置环境

MSYS2安装的工具和库位于 `/mingw64` 目录，需要将其添加到PATH：

```bash
# 在MSYS2 MinGW 64-bit终端中（已自动配置）
echo $PATH  # 应该包含 /mingw64/bin

# 或在Windows PowerShell/CMD中手动添加
set PATH=C:\msys64\mingw64\bin;%PATH%
```

### 构建步骤

```bash
# 进入项目目录
cd /d/projects/copilot/cpp-http-server

# 创建构建目录
mkdir build && cd build

# 配置项目（使用Ninja生成器，速度更快）
cmake -G Ninja ..

# 或使用MinGW Makefiles
cmake -G "MinGW Makefiles" ..

# 编译
cmake --build .

# 运行测试
ctest
```

## 包信息查询

```bash
# 搜索包
pacman -Ss spdlog

# 查看包信息
pacman -Si mingw-w64-x86_64-spdlog

# 列出已安装的包
pacman -Q | grep mingw-w64-x86_64

# 查看文件属于哪个包
pacman -Qo /mingw64/include/spdlog/spdlog.h
```

## MSYS2 vs vcpkg

### MSYS2优势
- 速度快：使用预编译二进制包，无需源码编译
- 集成度高：与MinGW-w64工具链无缝集成
- 包丰富：提供大量Windows编译好的库
- 易于管理：pacman命令简单直观

### vcpkg优势
- 跨平台：Windows/Linux/macOS统一体验
- 版本控制：vcpkg.json锁定依赖版本
- 源码编译：可自定义编译选项
- IDE集成：与Visual Studio/VSCode深度集成

### 如何选择

**推荐使用MSYS2如果**：
- 你已经使用MSYS2/MinGW64开发环境
- 需要快速安装依赖开始开发
- 主要在Windows上使用MinGW编译器

**推荐使用vcpkg如果**：
- 需要跨平台构建
- 需要精确控制依赖版本
- 使用Visual Studio或需要MSVC编译器

## 包版本对应

| 依赖 | MSYS2包名 | vcpkg包名 | 最低版本 |
|------|-----------|-----------|----------|
| spdlog | mingw-w64-x86_64-spdlog | spdlog | 1.x |
| Catch2 | mingw-w64-x86_64-catch | catch2 | 3.x |

## 常见问题

### Q1: CMake找不到包

**A**: 确保pkg-config已安装且库在标准路径：
```bash
pacman -S mingw-w64-x86_64-pkg-config
pkg-config --modversion spdlog
```

### Q2: 编译时找不到头文件

**A**: 检查MinGW64路径是否在PATH中：
```bash
# MSYS2终端
which g++  # 应该显示 /mingw64/bin/g++

# 查看默认include路径
g++ -xc++ -E -v -
```

### Q3: 链接错误

**A**: 确保使用MSYS2 MinGW 64-bit终端而非MSYS2 MSYS终端：
```bash
# 正确的终端会显示MINGW64
echo $MSYSTEM  # 应该输出 MINGW64
```

### Q4: CMake版本过低

**A**: MSYS2的CMake可能较旧，需要手动安装新版：
```bash
# 检查版本
cmake --version

# 如果 < 3.28，从CMake官网下载安装
# 或等待MSYS2更新包
```

## 依赖更新

```bash
# 更新所有包
pacman -Syu

# 仅更新特定包
pacman -S mingw-w64-x86_64-spdlog
```

## 卸载依赖

```bash
# 卸载包
pacman -R mingw-w64-x86_64-spdlog

# 卸载包及其依赖（谨慎使用）
pacman -Rs mingw-w64-x86_64-spdlog
```

## 参考资源

- [MSYS2官网](https://www.msys2.org/)
- [MSYS2包搜索](https://packages.msys2.org/)
- [MSYS2 Wiki](https://www.msys2.org/wiki/Home/)
- [pacman命令指南](https://wiki.archlinux.org/title/Pacman)
