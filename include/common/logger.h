#ifndef CACHE_COMMON_LOGGER_H
#define CACHE_COMMON_LOGGER_H

#include <string>
#include <mutex>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>

namespace cache {

/**
 * @brief 日志级别
 */
enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3,
    FATAL = 4
};

/**
 * @brief 日志类
 * 
 * 线程安全的日志记录器
 */
class Logger {
public:
    /**
     * @brief 获取单例实例
     */
    static Logger& getInstance();

    /**
     * @brief 初始化日志
     * @param filename 日志文件路径，空字符串表示输出到控制台
     * @param level 日志级别
     * @return 是否初始化成功
     */
    bool init(const std::string& filename, LogLevel level);

    /**
     * @brief 设置日志级别
     */
    void setLevel(LogLevel level) { level_ = level; }

    /**
     * @brief 获取日志级别
     */
    LogLevel getLevel() const { return level_; }

    /**
     * @brief 记录日志
     */
    void log(LogLevel level, const std::string& message);

    /**
     * @brief 刷新日志缓冲区
     */
    void flush();

    // 便捷方法
    void debug(const std::string& message) { log(LogLevel::DEBUG, message); }
    void info(const std::string& message) { log(LogLevel::INFO, message); }
    void warn(const std::string& message) { log(LogLevel::WARN, message); }
    void error(const std::string& message) { log(LogLevel::ERROR, message); }
    void fatal(const std::string& message) { log(LogLevel::FATAL, message); }

    // 禁止拷贝和赋值
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger();
    ~Logger();

    /**
     * @brief 获取当前时间字符串
     */
    std::string getCurrentTime();

    /**
     * @brief 获取日志级别字符串
     */
    std::string getLevelString(LogLevel level);

    std::mutex mutex_;               // 互斥锁
    std::ofstream file_stream_;      // 文件流
    bool console_output_ = true;     // 是否输出到控制台
    LogLevel level_ = LogLevel::INFO; // 日志级别
};

/**
 * @brief 日志宏定义
 */
#define LOG_DEBUG(msg) do { \
    std::ostringstream _oss; \
    _oss << msg; \
    cache::Logger::getInstance().debug(_oss.str()); \
} while(0)

#define LOG_INFO(msg) do { \
    std::ostringstream _oss; \
    _oss << msg; \
    cache::Logger::getInstance().info(_oss.str()); \
} while(0)

#define LOG_WARN(msg) do { \
    std::ostringstream _oss; \
    _oss << msg; \
    cache::Logger::getInstance().warn(_oss.str()); \
} while(0)

#define LOG_ERROR(msg) do { \
    std::ostringstream _oss; \
    _oss << msg; \
    cache::Logger::getInstance().error(_oss.str()); \
} while(0)

#define LOG_FATAL(msg) do { \
    std::ostringstream _oss; \
    _oss << msg; \
    cache::Logger::getInstance().fatal(_oss.str()); \
} while(0)

} // namespace cache

#endif // CACHE_COMMON_LOGGER_H
