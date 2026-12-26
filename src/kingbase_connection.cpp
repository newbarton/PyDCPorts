#include "kingbase_connection.h"

#include <libpq-fe.h>  // KingbaseES 客户端库与 libpq API 一致

#include <stdexcept>
#include <string>

namespace pydcports {

KingbaseConnection::KingbaseConnection() = default;

KingbaseConnection::~KingbaseConnection() {
    Close();
}

void KingbaseConnection::Connect(const std::string& connectionString) {
    Close();
    // KingbaseES conninfo 与 libpq 格式一致（host=... port=... dbname=... user=... password=...）
    _conn = PQconnectdb(connectionString.c_str());
    if (PQstatus(_conn) != CONNECTION_OK) {
        std::string err = PQerrorMessage(_conn);
        PQfinish(_conn);
        _conn = nullptr;
        throw std::runtime_error("PQconnectdb(KingbaseES) 失败: " + err);
    }
}

void KingbaseConnection::Execute(const std::string& sql) {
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

void KingbaseConnection::Close() {
    if (_conn != nullptr) {
        PQfinish(_conn);
        _conn = nullptr;
    }
}

bool KingbaseConnection::IsOpen() const {
    return _conn != nullptr && PQstatus(_conn) == CONNECTION_OK;
}

}  // namespace pydcports
