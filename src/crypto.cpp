#include "crypto.h"

#include <stdexcept>
#include <vector>

#include <openssl/evp.h>

namespace pydcports {

namespace {

// Byeis Safe Base64 字母表：-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz~
int SafeBase64Value(char c) {
    if (c == '-') return 0;
    if (c >= '0' && c <= '9') return (c - '0') + 1;
    if (c >= 'A' && c <= 'Z') return (c - 'A') + 11;
    if (c == '_') return 37;
    if (c >= 'a' && c <= 'z') return (c - 'a') + 38;
    return -1;
}

// 解码 Byeis Safe Base64（尾部 ~ 为填充）。
std::vector<uint8_t> SafeBase64Decode(const std::string& input) {
    size_t length = input.size();
    while (length > 0 && input[length - 1] == '~') {
        --length;
    }
    // 与 .NET FromSafeBase64String 一致：outBytes = length * 6 / 8
    std::vector<uint8_t> out(length * 6 / 8);
    size_t index = 0, pos = 0;
    size_t remain = length % 4;

    while (index < length - remain) {
        int buf[4];
        for (int i = 0; i < 4; ++i) {
            int v = SafeBase64Value(input[index + i]);
            if (v < 0) throw std::runtime_error("无效的 Safe Base64 字符");
            buf[i] = v;
        }
        out[pos] = static_cast<uint8_t>((buf[0] << 2) | (buf[1] >> 4));
        out[pos + 1] = static_cast<uint8_t>(((buf[1] & 15) << 4) | (buf[2] >> 2));
        out[pos + 2] = static_cast<uint8_t>(((buf[2] & 3) << 6) | buf[3]);
        index += 4;
        pos += 3;
    }
    switch (remain) {
        case 0:
            break;
        case 2: {
            int buf[2];
            for (int i = 0; i < 2; ++i) {
                int v = SafeBase64Value(input[index + i]);
                if (v < 0) throw std::runtime_error("无效的 Safe Base64 字符");
                buf[i] = v;
            }
            out[pos] = static_cast<uint8_t>((buf[0] << 2) | (buf[1] >> 4));
            break;
        }
        case 3: {
            int buf[3];
            for (int i = 0; i < 3; ++i) {
                int v = SafeBase64Value(input[index + i]);
                if (v < 0) throw std::runtime_error("无效的 Safe Base64 字符");
                buf[i] = v;
            }
            out[pos] = static_cast<uint8_t>((buf[0] << 2) | (buf[1] >> 4));
            out[pos + 1] = static_cast<uint8_t>((buf[1] << 4) | (buf[2] >> 2));
            break;
        }
        default:
            throw std::runtime_error("无效的 Safe Base64 长度");
    }
    return out;
}

// arrange：src 短则循环重复，长则截断前 targetLen 字节。
std::vector<uint8_t> Arrange(const uint8_t* src, size_t srcLen, size_t targetLen) {
    if (srcLen == 0) throw std::runtime_error("arrange: 空源");
    std::vector<uint8_t> out(targetLen);
    for (size_t i = 0; i < targetLen; ++i) {
        out[i] = src[i % srcLen];
    }
    return out;
}

}  // namespace

SecureBuffer DecryptConnectionString(const SecureBuffer& masterKey,
                                     const std::string& username,
                                     const std::string& cipherText) {
    // 1. 解码 Safe Base64 → 密文字节
    std::vector<uint8_t> cipher = SafeBase64Decode(cipherText);
    if (cipher.empty()) {
        throw std::runtime_error("密文为空");
    }

    // 2. 派生密钥与 IV（与 .NET 端一致）
    std::vector<uint8_t> key = Arrange(masterKey.data(), masterKey.size(), 32);

    std::string lowerUser = username;
    for (char& c : lowerUser) c = static_cast<char>(::tolower(static_cast<unsigned char>(c)));
    std::vector<uint8_t> iv = Arrange(reinterpret_cast<const uint8_t*>(lowerUser.data()),
                                      lowerUser.size(), 16);

    // 3. AES-256-CBC 解密（PKCS7）
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (ctx == nullptr) throw std::runtime_error("EVP_CIPHER_CTX_new 失败");

    SecureBuffer plain(cipher.size() + EVP_MAX_BLOCK_LENGTH);
    int len = 0, total = 0;

    bool ok =
        (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, key.data(), iv.data()) == 1) &&
        (EVP_DecryptUpdate(ctx, plain.data(), &len, cipher.data(), static_cast<int>(cipher.size())) == 1);
    if (ok) {
        total = len;
        ok = EVP_DecryptFinal_ex(ctx, plain.data() + len, &len) == 1;
        total += len;
    }
    EVP_CIPHER_CTX_free(ctx);

    // 立即擦除密钥与 IV
    PYDC_SECURE_ZERO(key.data(), key.size());
    PYDC_SECURE_ZERO(iv.data(), iv.size());

    if (!ok) {
        throw std::runtime_error("解密失败（密钥不匹配或密文损坏）");
    }

    plain.resize(total);
    return plain;
}

}  // namespace pydcports
