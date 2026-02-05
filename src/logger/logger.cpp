// logger.cpp - 日志模块实现

module httpserver.logger;

import <vector>;

namespace httpserver::logger {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::init(const std::string& name, 
                  LogLevel level, 
                  bool console,
                  const std::string& file_path) {
    std::vector<spdlog::sink_ptr> sinks;
    
    // 控制台输出
    if (console) {
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%n] %v");
        sinks.push_back(console_sink);
    }
    
    // 文件输出
    if (!file_path.empty()) {
        auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(file_path, true);
        file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%n] %v");
        sinks.push_back(file_sink);
    }
    
    // 创建logger
    if (!sinks.empty()) {
        logger_ = std::make_shared<spdlog::logger>(name, sinks.begin(), sinks.end());
        logger_->set_level(spdlog::level::trace);  // 设置为最低级别，由sink控制过滤
        spdlog::register_logger(logger_);
    } else {
        logger_ = spdlog::default_logger();
    }
    
    set_level(level);
}

void Logger::set_level(LogLevel level) {
    if (!logger_) return;
    
    switch (level) {
        case LogLevel::Trace:
            logger_->set_level(spdlog::level::trace);
            break;
        case LogLevel::Debug:
            logger_->set_level(spdlog::level::debug);
            break;
        case LogLevel::Info:
            logger_->set_level(spdlog::level::info);
            break;
        case LogLevel::Warn:
            logger_->set_level(spdlog::level::warn);
            break;
        case LogLevel::Error:
            logger_->set_level(spdlog::level::err);
            break;
        case LogLevel::Critical:
            logger_->set_level(spdlog::level::critical);
            break;
    }
}

void Logger::flush() {
    if (logger_) {
        logger_->flush();
    }
}

} // namespace httpserver::logger
