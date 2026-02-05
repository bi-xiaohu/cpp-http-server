// logger.cppm - 日志模块接口
// 封装spdlog，提供统一的日志API

export module httpserver.logger;

import <string>;
import <memory>;

// spdlog是C头文件库，需要用#include
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

export namespace httpserver::logger {

// ============================================================================
// LogLevel - 日志级别
// ============================================================================

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Critical
};

// ============================================================================
// Logger - 日志记录器封装
// ============================================================================

class Logger {
public:
    // 获取全局单例
    static Logger& instance();
    
    // 初始化日志系统
    void init(const std::string& name = "httpserver",
              LogLevel level = LogLevel::Info,
              bool console = true,
              const std::string& file_path = "");
    
    // 设置日志级别
    void set_level(LogLevel level);
    
    // 日志记录方法
    template<typename... Args>
    void trace(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->trace(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void debug(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->debug(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void info(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->info(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void warn(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->warn(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void error(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->error(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void critical(const std::string& fmt, Args&&... args) {
        if (logger_) {
            logger_->critical(fmt, std::forward<Args>(args)...);
        }
    }
    
    // 刷新日志缓冲区
    void flush();

private:
    Logger() = default;
    std::shared_ptr<spdlog::logger> logger_;
};

// ============================================================================
// 便捷宏定义（可选）
// ============================================================================

// 使用宏可以自动获取文件名和行号
#define LOG_TRACE(...)    httpserver::logger::Logger::instance().trace(__VA_ARGS__)
#define LOG_DEBUG(...)    httpserver::logger::Logger::instance().debug(__VA_ARGS__)
#define LOG_INFO(...)     httpserver::logger::Logger::instance().info(__VA_ARGS__)
#define LOG_WARN(...)     httpserver::logger::Logger::instance().warn(__VA_ARGS__)
#define LOG_ERROR(...)    httpserver::logger::Logger::instance().error(__VA_ARGS__)
#define LOG_CRITICAL(...) httpserver::logger::Logger::instance().critical(__VA_ARGS__)

} // namespace httpserver::logger
