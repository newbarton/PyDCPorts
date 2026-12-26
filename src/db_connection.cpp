#include "db_connection.h"

#ifdef PYDC_WITH_DUCKDB
#include "duckdb_connection.h"
#endif
#ifdef PYDC_WITH_POSTGRES
#include "postgres_connection.h"
#endif
#ifdef PYDC_WITH_KINGBASE
#include "kingbase_connection.h"
#endif
#ifdef PYDC_WITH_DAMENG
#include "dameng_connection.h"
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
    if (kind == "postgres" || kind == "postgresql") {
        return std::make_unique<PostgresConnection>();
    }
#endif
#ifdef PYDC_WITH_KINGBASE
    if (kind == "kingbase" || kind == "kingbasees") {
        return std::make_unique<KingbaseConnection>();
    }
#endif
#ifdef PYDC_WITH_DAMENG
    if (kind == "dameng") {
        return std::make_unique<DamengConnection>();
    }
#endif
#ifdef PYDC_WITH_MYSQL
    if (kind == "mysql") {
        return std::make_unique<MySqlConnection>();
    }
#endif
#ifdef PYDC_WITH_ODBC
    // 通用 ODBC：可用于未提供专用后端的数据库（含 Dameng 的 ODBC 驱动）
    if (kind == "odbc") {
        return std::make_unique<OdbcConnection>();
    }
#endif
    throw std::runtime_error("不支持的数据库类型：" + kind);
}

}  // namespace pydcports
