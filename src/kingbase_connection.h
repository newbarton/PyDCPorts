#pragma once
#include "db_connection.h"

// KingbaseES 客户端库（libkingbase）与 libpq API 兼容，同样使用 PGconn 不透明句柄。
struct pg_conn;

namespace pydcports {

// 人大金仓 KingbaseES 连接实现（基于专用客户端库 libkingbase / ksclient，API 与 libpq 一致）。
class KingbaseConnection : public DbConnection {
public:
    KingbaseConnection();
    ~KingbaseConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    pg_conn* _conn = nullptr;
};

}  // namespace pydcports
