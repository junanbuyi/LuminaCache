#ifndef CACHE_NETWORK_PROTOCOL_H
#define CACHE_NETWORK_PROTOCOL_H

#include <string>
#include <vector>
#include <memory>
#include <cstdint>

namespace cache {

/**
 * @brief RESP 数据类型
 */
enum class RespType {
    SIMPLE_STRING,   // + 简单字符串
    ERROR,           // - 错误
    INTEGER,         // : 整数
    BULK_STRING,     // $ 批量字符串
    ARRAY,           // * 数组
    NULL_TYPE        // _ 空值 (RESP3)
};

/**
 * @brief RESP 数据对象
 */
class RespObject {
public:
    RespObject(RespType type = RespType::SIMPLE_STRING);
    ~RespObject() = default;

    /**
     * @brief 获取数据类型
     */
    RespType getType() const { return type_; }

    /**
     * @brief 设置简单字符串
     */
    void setSimpleString(const std::string& str) { type_ = RespType::SIMPLE_STRING; str_value_ = str; }

    /**
     * @brief 获取简单字符串
     */
    const std::string& getSimpleString() const { return str_value_; }

    /**
     * @brief 设置错误
     */
    void setError(const std::string& err) { type_ = RespType::ERROR; str_value_ = err; }

    /**
     * @brief 获取错误
     */
    const std::string& getError() const { return str_value_; }

    /**
     * @brief 设置整数
     */
    void setInteger(int64_t val) { type_ = RespType::INTEGER; int_value_ = val; }

    /**
     * @brief 获取整数
     */
    int64_t getInteger() const { return int_value_; }

    /**
     * @brief 设置批量字符串
     */
    void setBulkString(const std::string& str) { type_ = RespType::BULK_STRING; str_value_ = str; }

    /**
     * @brief 获取批量字符串
     */
    const std::string& getBulkString() const { return str_value_; }

    /**
     * @brief 设置数组
     */
    void setArray(const std::vector<RespObject>& arr) { type_ = RespType::ARRAY; array_value_ = arr; }

    /**
     * @brief 获取数组
     */
    const std::vector<RespObject>& getArray() const { return array_value_; }

    /**
     * @brief 添加数组元素
     */
    void addArrayElement(const RespObject& obj) { array_value_.push_back(obj); }

    /**
     * @brief 设置为空
     */
    void setNull() { type_ = RespType::NULL_TYPE; }

    /**
     * @brief 是否为空
     */
    bool isNull() const { return type_ == RespType::NULL_TYPE; }

    /**
     * @brief 转换为字符串
     */
    std::string toString() const;

private:
    RespType type_;                            // 数据类型
    std::string str_value_;                    // 字符串值
    int64_t int_value_;                        // 整数值
    std::vector<RespObject> array_value_;      // 数组值
};

/**
 * @brief RESP 协议解析器
 * 
 * 解析 Redis 序列化协议 (RESP)
 */
class RespParser {
public:
    /**
     * @brief 构造函数
     */
    RespParser();
    ~RespParser() = default;

    /**
     * @brief 解析数据
     * @param data 数据指针
     * @param size 数据大小
     * @param parsed_count 输出参数，已解析的对象数量
     * @return 解析出的 RESP 对象数组
     */
    std::vector<RespObject> parse(const char* data, size_t size, size_t& parsed_count);

    /**
     * @brief 重置解析器状态
     */
    void reset();

    /**
     * @brief 是否有未完成的解析
     */
    bool hasPendingData() const { return !pending_data_.empty(); }

private:
    /**
     * @brief 解析一个 RESP 对象
     * @param data 数据指针
     * @param size 数据大小
     * @param consumed 输出参数，消耗的数据大小
     * @return 解析出的 RESP 对象
     */
    RespObject parseObject(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 解析简单字符串
     */
    RespObject parseSimpleString(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 解析错误
     */
    RespObject parseError(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 解析整数
     */
    RespObject parseInteger(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 解析批量字符串
     */
    RespObject parseBulkString(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 解析数组
     */
    RespObject parseArray(const char* data, size_t size, size_t& consumed);

    /**
     * @brief 查找 CRLF 位置
     */
    size_t findCRLF(const char* data, size_t size);

    std::string pending_data_;                  // 待解析的数据
};

/**
 * @brief RESP 协议序列化器
 * 
 * 将 RESP 对象序列化为字节流
 */
class RespSerializer {
public:
    /**
     * @brief 构造函数
     */
    RespSerializer();
    ~RespSerializer() = default;

    /**
     * @brief 序列化 RESP 对象
     * @param obj RESP 对象
     * @return 序列化后的字符串
     */
    std::string serialize(const RespObject& obj);

    /**
     * @brief 序列化简单字符串
     */
    std::string serializeSimpleString(const std::string& str);

    /**
     * @brief 序列化错误
     */
    std::string serializeError(const std::string& err);

    /**
     * @brief 序列化整数
     */
    std::string serializeInteger(int64_t val);

    /**
     * @brief 序列化批量字符串
     */
    std::string serializeBulkString(const std::string& str);

    /**
     * @brief 序列化数组
     */
    std::string serializeArray(const std::vector<RespObject>& arr);

    /**
     * @brief 序列化空值
     */
    std::string serializeNull();

    /**
     * @brief 创建简单字符串响应
     */
    static std::string createSimpleStringResponse(const std::string& str);

    /**
     * @brief 创建错误响应
     */
    static std::string createErrorResponse(const std::string& err);

    /**
     * @brief 创建整数响应
     */
    static std::string createIntegerResponse(int64_t val);

    /**
     * @brief 创建批量字符串响应
     */
    static std::string createBulkStringResponse(const std::string& str);

    /**
     * @brief 创建数组响应
     */
    static std::string createArrayResponse(const std::vector<std::string>& strs);

    /**
     * @brief 创建空响应
     */
    static std::string createNullResponse();

private:
    std::string buffer_;                       // 序列化缓冲区
};

} // namespace cache

#endif // CACHE_NETWORK_PROTOCOL_H
