cmake_minimum_required(VERSION 3.15)
project(HttpServer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

include_directories(include)

# Collect source files (will be added as implementation progresses)
file(GLOB_RECURSE CORE_SOURCES "src/core/*.cpp")
file(GLOB_RECURSE NET_SOURCES "src/net/*.cpp")
file(GLOB_RECURSE HTTP_SOURCES "src/http/*.cpp")
file(GLOB_RECURSE ROUTER_SOURCES "src/router/*.cpp")
file(GLOB_RECURSE MIDDLEWARE_SOURCES "src/middleware/*.cpp")
file(GLOB_RECURSE SERVER_SOURCES "src/server/*.cpp")

# Library target (will build when .cpp files exist)
set(ALL_SOURCES 
    ${CORE_SOURCES} 
    ${NET_SOURCES} 
    ${HTTP_SOURCES} 
    ${ROUTER_SOURCES} 
    ${MIDDLEWARE_SOURCES} 
    ${SERVER_SOURCES}
)

if(ALL_SOURCES)
    add_library(httpserver_lib STATIC ${ALL_SOURCES})
    
    if(WIN32)
        target_link_libraries(httpserver_lib ws2_32)
    endif()
    
    # Build examples if library exists
    file(GLOB EXAMPLE_SOURCES "examples/*.cpp")
    foreach(EXAMPLE_SRC ${EXAMPLE_SOURCES})
        get_filename_component(EXAMPLE_NAME ${EXAMPLE_SRC} NAME_WE)
        add_executable(${EXAMPLE_NAME} ${EXAMPLE_SRC})
        target_link_libraries(${EXAMPLE_NAME} httpserver_lib)
    endforeach()
else()
    message(STATUS "No source files found yet. Add .cpp files to src/ to build library.")
endif()

option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
