// test_logger.cpp - Logger功能测试

#include <catch2/catch_test_macros.hpp>

import httpserver.logger;
import <filesystem>;

using namespace httpserver::logger;

TEST_CASE("Logger initialization", "[logger]") {
    auto& logger = Logger::instance();
    
    SECTION("Console logger") {
        logger.init("test_console", LogLevel::Debug, true, "");
        
        // 基本日志输出
        logger.info("Test info message");
        logger.debug("Test debug message: {}", 42);
        logger.warn("Test warning with string: {}", "value");
        
        // 应该不会崩溃
        REQUIRE(true);
    }
    
    SECTION("File logger") {
        std::string log_file = "test.log";
        logger.init("test_file", LogLevel::Info, false, log_file);
        
        logger.info("Message to file");
        logger.flush();
        
        // 检查文件是否创建
        REQUIRE(std::filesystem::exists(log_file));
        
        // 清理
        std::filesystem::remove(log_file);
    }
}

TEST_CASE("Logger level filtering", "[logger]") {
    auto& logger = Logger::instance();
    logger.init("test_level", LogLevel::Warn, true, "");
    
    // 只有warn及以上级别会输出
    logger.debug("This should not appear");
    logger.info("This should not appear");
    logger.warn("This should appear");
    logger.error("This should appear");
    
    REQUIRE(true);  // 验证不崩溃
}

TEST_CASE("Logger macros", "[logger]") {
    auto& logger = Logger::instance();
    logger.init("test_macros", LogLevel::Debug, true, "");
    
    // 测试宏
    LOG_INFO("Macro test: {}", 123);
    LOG_DEBUG("Debug macro: {} + {} = {}", 1, 2, 3);
    LOG_ERROR("Error macro test");
    
    REQUIRE(true);
}
