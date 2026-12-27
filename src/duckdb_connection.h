#pragma once
#include <duckdb.h>

#include "db_connection.h"

namespace pydcports {

// DuckDB 连接实现（基于 DuckDB C API）。duckdb_database / duckdb_connection 均为指针 typedef。
class DuckDbConnection : public DbConnection {
public:
    DuckDbConnection();
    ~DuckDbConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    duckdb_database _db = nullptr;
    duckdb_connection _conn = nullptr;
};

}  // namespace pydcports
