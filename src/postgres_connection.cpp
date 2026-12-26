#include "postgres_connection.h"

#include <libpq-fe.h>

#include <stdexcept>
#include <string>

namespace pydcports {

PostgresConnection::PostgresConnection() = default;

PostgresConnection::~PostgresConnection() {
    Close();
}

void PostgresConnection::Connect(const std::string& connectionString) {
    Close();
    // 解密后的明文连接串即 libpq 的 conninfo（host=... port=... dbname=... user=... password=...）
    _conn = PQconnectdb(connectionString.c_str());
    if (PQstatus(_conn) != CONNECTION_OK) {
        std::string err = PQerrorMessage(_conn);
        PQfinish(_conn);
        _conn = nullptr;
        throw std::runtime_error("PQconnectdb 失败: " + err);
    }
}

void PostgresConnection::Execute(const std::string& sql) {
    if (!IsOpen()) {
        throw std::runtime_error("连接未建立");
    }
    PGresult* res = PQexec(_conn, sql.c_str());
    ExecStatusType status = PQresultStatus(res);
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        std::string err = PQresultErrorMessage(res);
        PQclear(res);
        throw std::runtime_error(err);
    }
    PQclear(res);
}

void PostgresConnection::Close() {
    if (_conn != nullptr) {
        PQfinish(_conn);
        _conn = nullptr;
    }
}

bool PostgresConnection::IsOpen() const {
    return _conn != nullptr && PQstatus(_conn) == CONNECTION_OK;
}

}  // namespace pydcports
