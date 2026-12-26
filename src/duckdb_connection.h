#pragma once
#include "db_connection.h"

struct duckdb_database;
struct duckdb_connection;

namespace pydcports {

// DuckDB 连接实现（基于 DuckDB C API）。
class DuckDbConnection : public DbConnection {
public:
    DuckDbConnection();
    ~DuckDbConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    duckdb_database* _db = nullptr;
    duckdb_connection* _conn = nullptr;
};

}  // namespace pydcports
