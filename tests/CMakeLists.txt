# 测试构建配置

find_package(Catch2 3 CONFIG REQUIRED)

# 收集所有测试文件
file(GLOB TEST_SOURCES "*.cpp")

if(TEST_SOURCES)
    # 创建测试可执行文件
    add_executable(httpserver_tests ${TEST_SOURCES})
    
    # 链接库和测试框架
    target_link_libraries(httpserver_tests PRIVATE 
        httpserver_lib 
        Catch2::Catch2WithMain
    )
    
    # 注册测试
    include(CTest)
    include(Catch)
    catch_discover_tests(httpserver_tests)
    
    message(STATUS "Building tests: ${TEST_SOURCES}")
else()
    message(STATUS "No test files found in tests/")
endif()
