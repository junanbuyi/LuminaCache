#include "network/protocol.h"
#include <iostream>
#include <cstdlib>

namespace cache {

RespObject::RespObject(RespType type) 
    : type_(type), int_value_(0) {
}

std::string RespObject::toString() const {
    switch (type_) {
        case RespType::SIMPLE_STRING:
            return "+" + str_value_ + "\r\n";
        case RespType::ERROR:
            return "-" + str_value_ + "\r\n";
        case RespType::INTEGER:
            return ":" + std::to_string(int_value_) + "\r\n";
        case RespType::BULK_STRING:
            return "$" + std::to_string(str_value_.size()) + "\r\n" + str_value_ + "\r\n";
        case RespType::ARRAY:
            {
                std::string result = "*" + std::to_string(array_value_.size()) + "\r\n";
                for (const auto& obj : array_value_) {
                    result += obj.toString();
                }
                return result;
            }
        case RespType::NULL_TYPE:
            return "$-1\r\n";
        default:
            return "";
    }
}

RespParser::RespParser() {
}

std::vector<RespObject> RespParser::parse(const char* data, size_t size, size_t& parsed_count) {
    std::vector<RespObject> result;
    parsed_count = 0;
    
    // 添加待解析数据
    pending_data_.append(data, size);
    
    size_t pos = 0;
    while (pos < pending_data_.size()) {
        size_t consumed = 0;
        RespObject obj = parseObject(pending_data_.c_str() + pos, 
                                     pending_data_.size() - pos, consumed);
        
        if (consumed == 0) {
            break;  // 数据不完整，等待更多数据
        }
        
        result.push_back(obj);
        pos += consumed;
        parsed_count++;
    }
    
    // 移除已解析的数据
    if (pos > 0) {
        pending_data_.erase(0, pos);
    }
    
    return result;
}

void RespParser::reset() {
    pending_data_.clear();
}

RespObject RespParser::parseObject(const char* data, size_t size, size_t& consumed) {
    consumed = 0;
    
    if (size == 0) {
        return RespObject(RespType::NULL_TYPE);
    }
    
    char type_char = data[0];
    
    switch (type_char) {
        case '+':
            return parseSimpleString(data, size, consumed);
        case '-':
            return parseError(data, size, consumed);
        case ':':
            return parseInteger(data, size, consumed);
        case '$':
            return parseBulkString(data, size, consumed);
        case '*':
            return parseArray(data, size, consumed);
        default:
            // 错误消息
            consumed = 0;
            return RespObject(RespType::ERROR);
    }
}

RespObject RespParser::parseSimpleString(const char* data, size_t size, size_t& consumed) {
    size_t crlf_pos = findCRLF(data, size);
    if (crlf_pos == std::string::npos) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string str(data + 1, crlf_pos - 1);
    consumed = crlf_pos + 2;
    
    RespObject obj(RespType::SIMPLE_STRING);
    obj.setSimpleString(str);
    return obj;
}

RespObject RespParser::parseError(const char* data, size_t size, size_t& consumed) {
    size_t crlf_pos = findCRLF(data, size);
    if (crlf_pos == std::string::npos) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string err(data + 1, crlf_pos - 1);
    consumed = crlf_pos + 2;
    
    RespObject obj(RespType::ERROR);
    obj.setError(err);
    return obj;
}

RespObject RespParser::parseInteger(const char* data, size_t size, size_t& consumed) {
    size_t crlf_pos = findCRLF(data, size);
    if (crlf_pos == std::string::npos) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string num_str(data + 1, crlf_pos - 1);
    int64_t num = std::stoll(num_str);
    consumed = crlf_pos + 2;
    
    RespObject obj(RespType::INTEGER);
    obj.setInteger(num);
    return obj;
}

RespObject RespParser::parseBulkString(const char* data, size_t size, size_t& consumed) {
    // 解析长度
    size_t crlf_pos = findCRLF(data, size);
    if (crlf_pos == std::string::npos) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string len_str(data + 1, crlf_pos - 1);
    int64_t len = std::stoll(len_str);
    
    if (len == -1) {
        // 空值
        consumed = crlf_pos + 2;
        return RespObject(RespType::NULL_TYPE);
    }
    
    // 检查是否有足够的数据
    if (size < crlf_pos + 2 + len + 2) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string str(data + crlf_pos + 2, len);
    consumed = crlf_pos + 2 + len + 2;
    
    RespObject obj(RespType::BULK_STRING);
    obj.setBulkString(str);
    return obj;
}

RespObject RespParser::parseArray(const char* data, size_t size, size_t& consumed) {
    // 解析数组长度
    size_t crlf_pos = findCRLF(data, size);
    if (crlf_pos == std::string::npos) {
        consumed = 0;
        return RespObject(RespType::NULL_TYPE);
    }
    
    std::string len_str(data + 1, crlf_pos - 1);
    int64_t len = std::stoll(len_str);
    
    if (len == -1) {
        // 空数组
        consumed = crlf_pos + 2;
        return RespObject(RespType::NULL_TYPE);
    }
    
    // 解析数组元素
    size_t pos = crlf_pos + 2;
    std::vector<RespObject> elements;
    
    for (int64_t i = 0; i < len; i++) {
        size_t element_consumed = 0;
        RespObject element = parseObject(data + pos, size - pos, element_consumed);
        
        if (element_consumed == 0) {
            // 数据不完整
            consumed = 0;
            return RespObject(RespType::NULL_TYPE);
        }
        
        elements.push_back(element);
        pos += element_consumed;
    }
    
    consumed = pos;
    
    RespObject obj(RespType::ARRAY);
    obj.setArray(elements);
    return obj;
}

size_t RespParser::findCRLF(const char* data, size_t size) {
    for (size_t i = 0; i + 1 < size; i++) {
        if (data[i] == '\r' && data[i + 1] == '\n') {
            return i;
        }
    }
    return std::string::npos;
}

RespSerializer::RespSerializer() {
}

std::string RespSerializer::serialize(const RespObject& obj) {
    switch (obj.getType()) {
        case RespType::SIMPLE_STRING:
            return serializeSimpleString(obj.getSimpleString());
        case RespType::ERROR:
            return serializeError(obj.getError());
        case RespType::INTEGER:
            return serializeInteger(obj.getInteger());
        case RespType::BULK_STRING:
            return serializeBulkString(obj.getBulkString());
        case RespType::ARRAY:
            return serializeArray(obj.getArray());
        case RespType::NULL_TYPE:
            return serializeNull();
        default:
            return "";
    }
}

std::string RespSerializer::serializeSimpleString(const std::string& str) {
    return "+" + str + "\r\n";
}

std::string RespSerializer::serializeError(const std::string& err) {
    return "-" + err + "\r\n";
}

std::string RespSerializer::serializeInteger(int64_t val) {
    return ":" + std::to_string(val) + "\r\n";
}

std::string RespSerializer::serializeBulkString(const std::string& str) {
    return "$" + std::to_string(str.size()) + "\r\n" + str + "\r\n";
}

std::string RespSerializer::serializeArray(const std::vector<RespObject>& arr) {
    std::string result = "*" + std::to_string(arr.size()) + "\r\n";
    for (const auto& obj : arr) {
        result += serialize(obj);
    }
    return result;
}

std::string RespSerializer::serializeNull() {
    return "$-1\r\n";
}

std::string RespSerializer::createSimpleStringResponse(const std::string& str) {
    return "+" + str + "\r\n";
}

std::string RespSerializer::createErrorResponse(const std::string& err) {
    return "-" + err + "\r\n";
}

std::string RespSerializer::createIntegerResponse(int64_t val) {
    return ":" + std::to_string(val) + "\r\n";
}

std::string RespSerializer::createBulkStringResponse(const std::string& str) {
    return "$" + std::to_string(str.size()) + "\r\n" + str + "\r\n";
}

std::string RespSerializer::createArrayResponse(const std::vector<std::string>& strs) {
    std::string result = "*" + std::to_string(strs.size()) + "\r\n";
    for (const auto& str : strs) {
        result += createBulkStringResponse(str);
    }
    return result;
}

std::string RespSerializer::createNullResponse() {
    return "$-1\r\n";
}

} // namespace cache
