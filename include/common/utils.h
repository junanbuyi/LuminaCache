#ifndef CACHE_COMMON_UTILS_H
#define CACHE_COMMON_UTILS_H

#include <string>
#include <vector>
#include <cstdint>

namespace cache {

/**
 * @brief 工具函数类
 */
class Utils {
public:
    /**
     * @brief 字符串分割
     * @param str 待分割字符串
     * @param delimiter 分隔符
     * @return 分割后的字符串数组
     */
    static std::vector<std::string> split(const std::string& str, char delimiter);

    /**
     * @brief 字符串分割（支持多个分隔符）
     * @param str 待分割字符串
     * @param delimiters 分隔符字符串
     * @return 分割后的字符串数组
     */
    static std::vector<std::string> split(const std::string& str, const std::string& delimiters);

    /**
     * @brief 字符串转小写
     */
    static std::string toLower(const std::string& str);

    /**
     * @brief 字符串转大写
     */
    static std::string toUpper(const std::string& str);

    /**
     * @brief 去除字符串首尾空白字符
     */
    static std::string trim(const std::string& str);

    /**
     * @brief 检查字符串是否以指定前缀开头
     */
    static bool startsWith(const std::string& str, const std::string& prefix);

    /**
     * @brief 检查字符串是否以指定后缀结尾
     */
    static bool endsWith(const std::string& str, const std::string& suffix);

    /**
     * @brief 获取当前时间戳（毫秒）
     */
    static int64_t getCurrentTimeMillis();

    /**
     * @brief 获取当前时间戳（秒）
     */
    static int64_t getCurrentTimeSeconds();

    /**
     * @brief 格式化字符串
     */
    static std::string formatString(const char* format, ...);

    /**
     * @brief 计算 CRC32 校验值
     */
    static uint32_t crc32(const void* data, size_t length);

    /**
     * @brief 生成随机数
     */
    static uint64_t randomUint64();

    /**
     * @brief 设置非阻塞模式
     */
    static bool setNonBlocking(int fd);

    /**
     * @brief 设置 TCP_NODELAY
     */
    static bool setTcpNoDelay(int fd, bool enable);

    /**
     * @brief 设置 SO_REUSEADDR
     */
    static bool setReuseAddr(int fd, bool enable);

    /**
     * @brief 获取错误信息字符串
     */
    static std::string getErrorMessage(int errnum);
};

} // namespace cache

#endif // CACHE_COMMON_UTILS_H
