#pragma once
#include "db_connection.h"

// libmysqlclient 的不透明句柄（typedef struct MYSQL MYSQL）
struct MYSQL;

namespace pydcports {

// MySQL 连接实现（基于 libmysqlclient，等价于 mysqlclient / PyMySQL 的 C 后端）。
class MySqlConnection : public DbConnection {
public:
    MySqlConnection();
    ~MySqlConnection() override;

    void Connect(const std::string& connectionString) override;
    void Execute(const std::string& sql) override;
    void Close() override;
    bool IsOpen() const override;

private:
    MYSQL* _mysql = nullptr;
};

}  // namespace pydcports
