#include "db_connection.h"

#ifdef PYDC_WITH_DUCKDB
#include "duckdb_connection.h"
#endif

#ifdef PYDC_WITH_POSTGRES
#include "postgres_connection.h"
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
    // 可在此扩展 mysqlclient / ODBC 等实现
    throw std::runtime_error("不支持的数据库类型：" + kind);
}

}  // namespace pydcports
