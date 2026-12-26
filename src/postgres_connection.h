#pragma once
#include "db_connection.h"

// libpq 的不透明句柄（typedef struct pg_conn PGconn）
struct pg_conn;

namespace pydcports {

// PostgreSQL 连接实现（基于 libpq，等价于 psycopg2 / psycopg 底层所用的 C 客户端库）。
class PostgresConnection : public DbConnection {
public:
    PostgresConnection();
    ~PostgresConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    pg_conn* _conn = nullptr;
};

}  // namespace pydcports
