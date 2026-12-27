#include "duckdb_connection.h"

#include <stdexcept>
#include <string>

#include "conn_string.h"

namespace pydcports {

namespace {
// 从 Byeis 风格的连接串中提取 DuckDB 数据库路径（形如 "Data Source=<path>" 或直接是路径）。
std::string ExtractPath(const std::string& connStr) {
    auto map = ParseConnString(connStr);
    if (!map.empty()) {
        std::string path = GetValue(map, {"data source", "database", "db", "path"});
        if (!path.empty()) {
            return path;
        }
    }
    return connStr;
}
}  // namespace

DuckDbConnection::DuckDbConnection() = default;

DuckDbConnection::~DuckDbConnection() {
    Close();
}

void DuckDbConnection::Connect(const std::string& connectionString) {
    Close();
    std::string path = ExtractPath(connectionString);
    if (path.empty()) {
        path = ":memory:";
    }

    duckdb_database db = nullptr;
    char* err = nullptr;
    if (duckdb_open_ext(path.c_str(), &db, nullptr, &err) == DuckDBError) {
        std::string msg = err ? err : "未知错误";
        if (err) {
            duckdb_free(err);
        }
        throw std::runtime_error("duckdb_open 失败: " + msg);
    }
    duckdb_connection conn = nullptr;
    if (duckdb_connect(db, &conn) == DuckDBError) {
        duckdb_close(&db);
        throw std::runtime_error("duckdb_connect 失败");
    }
    _db = db;
    _conn = conn;
}

void DuckDbConnection::Execute(const std::string& sql) {
    if (!IsOpen()) {
        throw std::runtime_error("连接未建立");
    }
    duckdb_result result;
    if (duckdb_query(_conn, sql.c_str(), &result) == DuckDBError) {
        const char* msg = duckdb_result_error(&result);
        std::string err = msg ? msg : "未知错误";
        duckdb_destroy_result(&result);
        throw std::runtime_error(err);
    }
    duckdb_destroy_result(&result);
}

void DuckDbConnection::Close() {
    if (_conn != nullptr) {
        duckdb_disconnect(&_conn);
        _conn = nullptr;
    }
    if (_db != nullptr) {
        duckdb_close(&_db);
        _db = nullptr;
    }
}

bool DuckDbConnection::IsOpen() const {
    return _conn != nullptr;
}

}  // namespace pydcports
