#include "db_connection.h"

#ifdef PYDC_WITH_DUCKDB
#include "duckdb_connection.h"
#endif
#ifdef PYDC_WITH_POSTGRES
#include "postgres_connection.h"
#endif
#ifdef PYDC_WITH_MYSQL
#include "mysql_connection.h"
#endif
#ifdef PYDC_WITH_ODBC
#include "odbc_connection.h"
#endif

#include <stdexcept>

namespace pydcports {

std::unique_ptr<DbConnection> CreateConnection(const std::string& kind) {
#ifdef PYDC_WITH_DUCKDB
    if (kind == "duckdb") {
        return std::make_unique<DuckDbConnection>();
    }
#endif
#ifdef PYDC_WITH_POSTGRES
    // KingbaseES 与 PostgreSQL 协议兼容，复用 libpq 后端
    if (kind == "postgres" || kind == "postgresql" || kind == "kingbase" || kind == "kingbasees") {
        return std::make_unique<PostgresConnection>();
    }
#endif
#ifdef PYDC_WITH_MYSQL
    if (kind == "mysql") {
        return std::make_unique<MySqlConnection>();
    }
#endif
#ifdef PYDC_WITH_ODBC
    // Dameng 及其它数据库通过 ODBC 驱动访问
    if (kind == "odbc" || kind == "dameng") {
        return std::make_unique<OdbcConnection>();
    }
#endif
    // 可在此扩展更多后端
    throw std::runtime_error("不支持的数据库类型：" + kind);
}

}  // namespace pydcports
