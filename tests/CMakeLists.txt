cmake_minimum_required(VERSION 3.15)

add_executable(test_core test_core.cpp)
target_link_libraries(test_core httpserver_lib)

add_test(NAME TestCore COMMAND test_core)
