cmake_minimum_required(VERSION 3.28)  # C++20 modules需要CMake 3.28+
project(HttpServer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 启用C++20 modules实验性支持（CMake 3.28+）
set(CMAKE_EXPERIMENTAL_CXX_MODULE_CMAKE_API "2182bf5c-ef0d-489a-91da-49dbc3090d2a")
set(CMAKE_EXPERIMENTAL_CXX_MODULE_DYNDEP 1)

if(MSVC)
    add_compile_options(/W4 /utf-8)
    # MSVC模块支持（使用/interface标志）
    add_compile_options(/experimental:module)
else()
    add_compile_options(-Wall -Wextra -pedantic)
    # GCC 11+和Clang 16+支持C++20 modules
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fmodules-ts)
    endif()
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Module接口文件（.cppm或.ixx）
# 按依赖顺序列出：Core → Network → HTTP → Router/Middleware → Server
set(MODULE_INTERFACES
    modules/core/core.cppm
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
    
    # Windows需要链接ws2_32
    if(WIN32)
        target_link_libraries(httpserver_lib ws2_32)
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
