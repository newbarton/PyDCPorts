#pragma once
#include <string>
#include "secure_buffer.h"

namespace pydcports {

// 解密 Byeis 加密的密文（Safe Base64 编码），返回明文连接串（调用方用完应立即 wipe）。
// masterKey: 主密钥原始字节（来自 KeyProvider，长度任意，内部会 arrange 到 32 字节）。
// username:  用于派生 IV 的用户名。
// cipherText: Byeis Safe Base64 密文。
SecureBuffer DecryptConnectionString(const SecureBuffer& masterKey,
                                     const std::string& username,
                                     const std::string& cipherText);

}  // namespace pydcports
