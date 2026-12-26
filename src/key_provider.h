#pragma once
#include <memory>
#include "secure_buffer.h"

namespace pydcports {

// 主密钥提供器接口：使用者可自定义（例如接入公司 KMS/HSM）。
class IKeyProvider {
public:
    virtual ~IKeyProvider() = default;
    // 返回主密钥原始字节；调用方用完应立即擦除。
    virtual SecureBuffer GetMasterKey() = 0;
};

// 根据 PYDC_KEY_PROVIDER 环境变量创建对应的密钥提供器。
// 支持：env（默认）/ file / dpapi（Windows）。
std::unique_ptr<IKeyProvider> CreateKeyProvider();

}  // namespace pydcports
