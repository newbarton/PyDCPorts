#pragma once
#include "db_connection.h"

namespace pydcports {

// 达梦（DM8）连接实现，基于专用 DPI C API（dpi.h + libdmdpi.so / dmdpi.dll）。
// 注意：DPI 是 Oracle-OCI 风格的接口，需安装达梦客户端 SDK 后编译验证。
class DamengConnection : public DbConnection {
public:
    DamengConnection();
    ~DamengConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    void* _conn = nullptr;  // dpi 服务上下文句柄
};

}  // namespace pydcports
