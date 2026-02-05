// test_buffer.cpp - Buffer类单元测试示例

#include <catch2/catch_test_macros.hpp>

import httpserver.core;

using namespace httpserver::core;

TEST_CASE("Buffer basic operations", "[buffer]") {
    Buffer buf(10);
    
    SECTION("Initial state") {
        REQUIRE(buf.readable_bytes() == 0);
        REQUIRE(buf.writable_bytes() >= 10);
    }
    
    SECTION("Append data") {
        const char* data = "Hello";
        buf.append(data, 5);
        
        REQUIRE(buf.readable_bytes() == 5);
        REQUIRE(std::string(buf.peek(), 5) == "Hello");
    }
    
    SECTION("Consume data") {
        buf.append("World", 5);
        buf.consume(2);
        
        REQUIRE(buf.readable_bytes() == 3);
        REQUIRE(std::string(buf.peek(), 3) == "rld");
    }
    
    SECTION("Auto resize") {
        std::string large_data(100, 'x');
        buf.append(large_data.data(), large_data.size());
        
        REQUIRE(buf.readable_bytes() == 100);
    }
}

TEST_CASE("Buffer edge cases", "[buffer]") {
    Buffer buf(5);
    
    SECTION("Empty buffer consume") {
        buf.consume(10);  // 应该安全处理
        REQUIRE(buf.readable_bytes() == 0);
    }
    
    SECTION("Read line not found") {
        buf.append("incomplete", 10);
        auto line = buf.read_line();
        
        REQUIRE(!line.has_value());  // 没有换行符
    }
    
    SECTION("Read line with \\r\\n") {
        buf.append("Line1\r\nLine2", 12);
        auto line = buf.read_line();
        
        REQUIRE(line.has_value());
        REQUIRE(*line == "Line1");
        REQUIRE(buf.readable_bytes() == 5);  // "Line2" 剩余
    }
}
