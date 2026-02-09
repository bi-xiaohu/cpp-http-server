// core.cppm - Core模块接口
// 提供基础类型和工具函数

export module httpserver.core;

import <memory>;
import <string>;
import <cstring>;
import <string_view>;

export namespace httpserver::core {

// ============================================================================
// Buffer - 可移动的动态缓冲区
// ============================================================================

class Buffer {
public:
    explicit Buffer(size_t capacity = 4096);
    ~Buffer() = default;
    
    void append(const char* data, size_t len);
    void append(std::string_view str);
    
    const char* data() const { return buffer_.get(); }
    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }
    
    void consume(size_t n);
    void clear();
    void reserve(size_t new_capacity);
    
    // 不可拷贝，可移动
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;
    
private:
    std::unique_ptr<char[]> buffer_;
    size_t size_;
    size_t capacity_;
};

// ============================================================================
// Result<T> - 类似std::expected的错误处理类型
// ============================================================================

template<typename T, typename E = std::string>
class Result {
public:
    static Result ok(T value) {
        Result r;
        r.ok_ = true;
        r.value_ = std::move(value);
        return r;
    }
    
    static Result err(E error) {
        Result r;
        r.ok_ = false;
        r.error_ = std::move(error);
        return r;
    }
    
    bool is_ok() const { return ok_; }
    bool is_err() const { return !ok_; }
    
    T& value() { return value_; }
    const T& value() const { return value_; }
    
    const E& error() const { return error_; }
    
    explicit operator bool() const { return is_ok(); }
    
private:
    Result() = default;
    bool ok_;
    T value_;
    E error_;
};

// Result<void> 特化
template<typename E>
class Result<void, E> {
public:
    static Result ok() {
        Result r;
        r.ok_ = true;
        return r;
    }
    
    static Result err(E error) {
        Result r;
        r.ok_ = false;
        r.error_ = std::move(error);
        return r;
    }
    
    bool is_ok() const { return ok_; }
    bool is_err() const { return !ok_; }
    const E& error() const { return error_; }
    explicit operator bool() const { return is_ok(); }
    
private:
    Result() = default;
    bool ok_;
    E error_;
};

// ============================================================================
// 字符串工具函数
// ============================================================================

std::string trim(std::string_view str);
std::string to_lower(std::string_view str);

} // namespace httpserver::core
