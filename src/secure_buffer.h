#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#define PYDC_SECURE_ZERO(p, n) SecureZeroMemory((p), (n))
#else
#include <cstring>
#define PYDC_SECURE_ZERO(p, n) explicit_bzero((p), (n))
#endif

namespace pydcports {

// 自动在析构时擦除的字节缓冲，用于存放密钥与解密后的明文。
class SecureBuffer {
public:
    SecureBuffer() = default;

    explicit SecureBuffer(size_t size) : _data(size, 0) {}

    SecureBuffer(const uint8_t* ptr, size_t size) : _data(ptr, ptr + size) {}

    SecureBuffer(SecureBuffer&& other) noexcept : _data(std::move(other._data)) {
        other._data.clear();
    }

    SecureBuffer& operator=(SecureBuffer&& other) noexcept {
        if (this != &other) {
            wipe();
            _data = std::move(other._data);
            other._data.clear();
        }
        return *this;
    }

    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;

    ~SecureBuffer() { wipe(); }

    uint8_t* data() { return _data.data(); }
    const uint8_t* data() const { return _data.data(); }
    size_t size() const { return _data.size(); }
    bool empty() const { return _data.empty(); }

    void resize(size_t size) { _data.resize(size, 0); }

    std::vector<uint8_t>& vec() { return _data; }
    const std::vector<uint8_t>& vec() const { return _data; }

    void wipe() {
        if (!_data.empty()) {
            PYDC_SECURE_ZERO(_data.data(), _data.size());
            _data.clear();
        }
    }

    // 转换为 std::string（用于传给客户端库 API），调用方用完应立即 wipe。
    std::string to_string() const {
        return std::string(reinterpret_cast<const char*>(_data.data()), _data.size());
    }

private:
    std::vector<uint8_t> _data;
};

}  // namespace pydcports
