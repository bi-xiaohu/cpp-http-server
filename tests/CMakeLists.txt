# 测试构建配置

# 查找Catch2（支持vcpkg和系统包管理器）
find_package(Catch2 3 CONFIG)
if(NOT Catch2_FOUND)
    # 尝试使用pkg-config（MSYS2等系统包管理器）
    find_package(PkgConfig)
    if(PkgConfig_FOUND)
        pkg_check_modules(CATCH2 catch2-with-main)
    endif()
    if(NOT CATCH2_FOUND)
        message(WARNING "Catch2 not found. Tests will not be built. Install via: pacman -S mingw-w64-x86_64-catch")
        return()
    endif()
endif()

# 收集所有测试文件
file(GLOB TEST_SOURCES "*.cpp")

if(TEST_SOURCES)
    # 创建测试可执行文件
    add_executable(httpserver_tests ${TEST_SOURCES})
    
    # 链接库和测试框架
    if(TARGET Catch2::Catch2WithMain)
        # vcpkg方式
        target_link_libraries(httpserver_tests PRIVATE 
            httpserver_lib 
            Catch2::Catch2WithMain
        )
        
        # 注册测试
        include(CTest)
        include(Catch)
        catch_discover_tests(httpserver_tests)
    elseif(CATCH2_FOUND)
        # pkg-config方式（MSYS2等）
        target_link_libraries(httpserver_tests PRIVATE 
            httpserver_lib
            ${CATCH2_LIBRARIES}
        )
        target_include_directories(httpserver_tests PRIVATE ${CATCH2_INCLUDE_DIRS})
        
        # 注册测试
        include(CTest)
        add_test(NAME httpserver_tests COMMAND httpserver_tests)
    endif()
    
    message(STATUS "Building tests: ${TEST_SOURCES}")
else()
    message(STATUS "No test files found in tests/")
endif()
