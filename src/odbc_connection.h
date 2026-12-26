#pragma once
#include "db_connection.h"

namespace pydcports {

// ODBC 连接实现（基于 unixODBC / Windows ODBC 的 C API）。
class OdbcConnection : public DbConnection {
public:
    OdbcConnection();
    ~OdbcConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    void* _henv = nullptr;   // SQLHENV
    void* _hdbc = nullptr;   // SQLHDBC
};

}  // namespace pydcports
