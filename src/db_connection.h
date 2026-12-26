#pragma once
#include <memory>
#include <string>

namespace pydcports {

// 数据库连接抽象：各数据库客户端库的具体实现（DuckDB/libpq/mysqlclient/ODBC…）实现本接口。
class DbConnection {
public:
    virtual ~DbConnection() = default;

    // 用解密后的明文连接串建立连接。
    virtual void Connect(const std::string& connectionString) = 0;

    // 执行 SQL。
    virtual void Execute(const std::string& sql) = 0;

    virtual void Close() = 0;
    virtual bool IsOpen() const = 0;
};

// 根据数据库类型创建连接。当前支持 "duckdb"。
std::unique_ptr<DbConnection> CreateConnection(const std::string& kind);

}  // namespace pydcports
