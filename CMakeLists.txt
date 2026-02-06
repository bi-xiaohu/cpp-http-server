cmake_minimum_required(VERSION 3.28)  # C++20 modules需要CMake 3.28+
project(HttpServer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 启用C++20 modules实验性支持（CMake 3.28+）
set(CMAKE_EXPERIMENTAL_CXX_MODULE_CMAKE_API "2182bf5c-ef0d-489a-91da-49dbc3090d2a")
set(CMAKE_EXPERIMENTAL_CXX_MODULE_DYNDEP 1)

# vcpkg工具链文件（如果存在）
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()

# 编译器配置
if(MSVC)
    add_compile_options(/W4 /utf-8)
    add_compile_options(/experimental:module)
elseif(MINGW)
    # MinGW64特定配置
    add_compile_options(-Wall -Wextra -pedantic)
    # MinGW的GCC版本如果支持modules（GCC 11+）
    if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
        # GCC 15+对C++20模块有很好的支持
        add_compile_options(-fmodules-ts)
    endif()
    # MinGW需要定义宏避免某些Windows API冲突
    add_definitions(-DWIN32_LEAN_AND_MEAN -D_WIN32_WINNT=0x0601)
else()
    # GCC/Clang on Linux/Unix
    add_compile_options(-Wall -Wextra -pedantic)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
            # GCC 15+ C++20模块支持
            add_compile_options(-fmodules-ts)
        endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fmodules-ts)
    endif()
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Module接口文件（.cppm或.ixx）
# 按依赖顺序列出：Core → Logger → Network → HTTP → Router/Middleware → Server
set(MODULE_INTERFACES
    modules/core/core.cppm
    modules/logger/logger.cppm
    modules/net/net.cppm
    modules/http/http.cppm
    modules/router/router.cppm
    modules/middleware/middleware.cppm
    modules/server/server.cppm
)

# 实现文件（.cpp）
file(GLOB_RECURSE IMPL_SOURCES "src/*/*.cpp")

# 检查模块接口文件是否存在
set(EXISTING_MODULES)
foreach(MODULE_FILE ${MODULE_INTERFACES})
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${MODULE_FILE}")
        list(APPEND EXISTING_MODULES ${MODULE_FILE})
    endif()
endforeach()

if(EXISTING_MODULES OR IMPL_SOURCES)
    # 查找依赖包（支持vcpkg和系统包管理器）
    find_package(spdlog CONFIG)
    if(NOT spdlog_FOUND)
        # 尝试使用pkg-config（MSYS2等系统包管理器）
        find_package(PkgConfig)
        if(PkgConfig_FOUND)
            pkg_check_modules(SPDLOG REQUIRED spdlog)
        else()
            message(FATAL_ERROR "spdlog not found. Please install via vcpkg or system package manager (e.g., MSYS2: pacman -S mingw-w64-x86_64-spdlog)")
        endif()
    endif()
    
    # 创建静态库
    add_library(httpserver_lib STATIC)
    
    # 添加模块接口文件（如果存在）
    if(EXISTING_MODULES)
        target_sources(httpserver_lib
            PUBLIC
                FILE_SET CXX_MODULES FILES ${EXISTING_MODULES}
        )
        message(STATUS "Building with C++20 modules: ${EXISTING_MODULES}")
    endif()
    
    # 添加实现文件
    if(IMPL_SOURCES)
        target_sources(httpserver_lib PRIVATE ${IMPL_SOURCES})
    endif()
    
    # 链接依赖
    if(TARGET spdlog::spdlog)
        # vcpkg方式
        target_link_libraries(httpserver_lib PUBLIC spdlog::spdlog)
    elseif(SPDLOG_FOUND)
        # pkg-config方式（MSYS2等）
        target_include_directories(httpserver_lib PUBLIC ${SPDLOG_INCLUDE_DIRS})
        target_link_libraries(httpserver_lib PUBLIC ${SPDLOG_LIBRARIES})
    endif()
    
    # Windows/MinGW需要链接ws2_32
    if(WIN32)
        target_link_libraries(httpserver_lib PUBLIC ws2_32)
    endif()
    
    # 构建示例程序
    file(GLOB EXAMPLE_SOURCES "examples/*.cpp")
    foreach(EXAMPLE_SRC ${EXAMPLE_SOURCES})
        get_filename_component(EXAMPLE_NAME ${EXAMPLE_SRC} NAME_WE)
        add_executable(${EXAMPLE_NAME} ${EXAMPLE_SRC})
        target_link_libraries(${EXAMPLE_NAME} httpserver_lib)
    endforeach()
else()
    message(STATUS "No source files found. Add .cppm files to modules/ and .cpp files to src/ to build.")
endif()

# 测试（可选）
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
