module httpserver.core;

import <memory>;
import <string>;
import <cstring>;

namespace httpserver::core {
    Buffer::Buffer(size_t capacity)
     : buffer_(std::make_unique<char[]>(capacity))
     , size_(0)
     , capacity_(capacity) {

     }

     Buffer::~Buffer() = default;

     Buffer::Buffer(Buffer&& other) noexcept
      : buffer_(std::move(other.buffer_))
      , size_(other.size_)
      , capacity_(other.capacity_) {
         other.size_ = 0;
         other.capacity_ = 0;
     }

     Buffer& Buffer::operator=(Buffer&& other) noexcept {
         if (this != &other) {
             buffer_ = std::move(other.buffer_);
             size_ = other.size_;
             capacity_ = other.capacity_;
             other.size_ = 0;
             other.capacity_ = 0;
         }
         return *this;
     }

     void Buffer::append(const char* data, size_t len) {
        if (size_ + len > capacity_) {
            reserve((size_ + len) * 2);
        }
        std::memcpy(buffer_.get() + size_, data, len);
        size_ += len;
     }

     void Buffer::append(std::string_view str) {
        append(str.data(), str.size());
     }

     void Buffer::consume(size_t n) {
        if (n >= size_) {
            clear();
        } else {
            std::memmove(buffer_.get(), buffer_.get() + n, size_ - n);
            size_ = size_ - n;
        }
     }

     void Buffer::clear() {
        size_ = 0;
     }

     void Buffer::reserve(size_t new_capacity) {
        if (new_capacity > capacity_) {
            auto new_buffer = std::make_unique<char[]>(new_capacity);
            std::memcpy(new_buffer.get(), buffer_.get(), size_);
            buffer_ = std::move(new_buffer);
            capacity_ = new_capacity;
        }
     }
}

