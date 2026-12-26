#include "key_provider.h"

#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

namespace pydcports {

namespace {

std::string GetEnv(const char* name) {
    const char* v = std::getenv(name);
    return v == nullptr ? std::string() : std::string(v);
}

// 解析 "base64:..." 或 "hex:..." 或无前缀（按 hex 处理）的密钥字符串。
SecureBuffer DecodeKeyText(const std::string& text) {
    std::string body = text;
    if (body.rfind("base64:", 0) == 0) {
        body = body.substr(7);
        // 极简 base64 解码（演示用；生产可用 OpenSSL EVP_DecodeBlock）
        const std::string alphabet =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::vector<uint8_t> out;
        int val = 0, bits = 0;
        for (char c : body) {
            if (c == '=') break;
            size_t pos = alphabet.find(c);
            if (pos == std::string::npos) continue;
            val = (val << 6) | static_cast<int>(pos);
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                out.push_back(static_cast<uint8_t>((val >> bits) & 0xff));
            }
        }
        return SecureBuffer(out.data(), out.size());
    }

    if (body.rfind("hex:", 0) == 0) {
        body = body.substr(4);
    }
    auto hexVal = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::vector<uint8_t> out;
    for (size_t i = 0; i + 1 < body.size(); i += 2) {
        int hi = hexVal(body[i]);
        int lo = hexVal(body[i + 1]);
        if (hi < 0 || lo < 0) {
            throw std::runtime_error("无效的 hex 密钥");
        }
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return SecureBuffer(out.data(), out.size());
}

class EnvVarKeyProvider : public IKeyProvider {
public:
    SecureBuffer GetMasterKey() override {
        std::string v = GetEnv("PYDC_MASTER_KEY");
        if (v.empty()) {
            throw std::runtime_error(
                "未设置 PYDC_MASTER_KEY 环境变量（且未配置其它密钥提供器）");
        }
        SecureBuffer key = DecodeKeyText(v);
        if (key.size() != 32) {
            throw std::runtime_error("主密钥长度必须为 32 字节（AES-256）");
        }
        return key;
    }
};

class FileKeyProvider : public IKeyProvider {
public:
    SecureBuffer GetMasterKey() override {
        std::string path = GetEnv("PYDC_KEY_FILE");
        if (path.empty()) {
            throw std::runtime_error("PYDC_KEY_PROVIDER=file 时需设置 PYDC_KEY_FILE");
        }
        std::ifstream f(path, std::ios::binary);
        if (!f) {
            throw std::runtime_error("无法打开密钥文件：" + path);
        }
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                                  std::istreambuf_iterator<char>());
        // 去掉可能的换行/空白
        std::string text(data.begin(), data.end());
        std::string trimmed;
        for (char c : text) {
            if (c != '\n' && c != '\r' && c != ' ' && c != '\t') {
                trimmed.push_back(c);
            }
        }
        SecureBuffer key = DecodeKeyText(trimmed);
        if (key.size() != 32) {
            throw std::runtime_error("主密钥长度必须为 32 字节（AES-256）");
        }
        return key;
    }
};

}  // namespace

std::unique_ptr<IKeyProvider> CreateKeyProvider() {
    std::string provider = GetEnv("PYDC_KEY_PROVIDER");
    if (provider.empty() || provider == "env") {
        return std::make_unique<EnvVarKeyProvider>();
    }
    if (provider == "file") {
        return std::make_unique<FileKeyProvider>();
    }
    // dpapi / keychain / libsecret / tpm 等可在本处按平台扩展
    throw std::runtime_error("不支持的密钥提供器：" + provider);
}

}  // namespace pydcports
