#include "duckdb_connection.h"

#include <stdexcept>
#include <string>

#include <duckdb.h>

#include "secure_buffer.h"

namespace pydcports {

namespace {
// 从 Byeis 风格的连接串中提取 DuckDB 数据库路径（形如 "Data Source=<path>" 或直接是路径）。
std::string ExtractPath(const std::string& connStr) {
    const std::string prefix = "data source=";
    size_t pos = connStr.find(prefix);
    if (pos != std::string::npos) {
        std::string rest = connStr.substr(pos + prefix.size());
        // 去掉后续的分号分隔的其它键值
        size_t semi = rest.find(';');
        if (semi != std::string::npos) rest = rest.substr(0, semi);
        // 去掉可能的首尾空格/引号
        size_t b = rest.find_first_not_of(" \t\"");
        size_t e = rest.find_last_not_of(" \t\"");
        if (b == std::string::npos) return std::string();
        return rest.substr(b, e - b + 1);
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
    // 解密后的明文需谨慎处理：这里直接交给 duckdb_open 后，原 SecureBuffer 由调用方清零。
    if (path.empty()) {
        path = ":memory:";
    }

    duckdb_database* db = nullptr;
    char* err = nullptr;
    if (duckdb_open(path.c_str(), &db) == DuckDBError) {
        throw std::runtime_error("duckdb_open 失败");
    }
    duckdb_connection* conn = nullptr;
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

std::unique_ptr<DbConnection> CreateConnection(const std::string& kind) {
    if (kind == "duckdb") {
        return std::make_unique<DuckDbConnection>();
    }
    // 可在此扩展 libpq / mysqlclient / ODBC 等实现
    throw std::runtime_error("不支持的数据库类型：" + kind);
}

}  // namespace pydcports
