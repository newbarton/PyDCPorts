#include "dameng_connection.h"

#include <dpi.h>  // 达梦 DPI 头文件（Oracle-OCI 风格）

#include <stdexcept>
#include <string>

#include "conn_string.h"

namespace pydcports {

DamengConnection::DamengConnection() = default;

DamengConnection::~DamengConnection() {
    Close();
}

void DamengConnection::Connect(const std::string& connectionString) {
    Close();
    auto map = ParseConnString(connectionString);

    std::string host = GetValue(map, {"server", "host", "data source"});
    std::string port = GetValue(map, {"port"});
    std::string user = GetValue(map, {"uid", "user", "user id"});
    std::string pass = GetValue(map, {"pwd", "password"});
    std::string db = GetValue(map, {"database", "service name", "db"});

    // 构造 DPI 连接串：host:port 或 host:port/service_name
    std::string connStr = host;
    if (!port.empty()) {
        connStr += ":" + port;
    }
    if (!db.empty()) {
        connStr += "/" + db;
    }

    // 分配服务上下文句柄
    sdint4 err = 0;
    _conn = dpi_alloc_handle(DPI_HTYPE_SVCCTX, nullptr, &err);
    if (_conn == nullptr) {
        throw std::runtime_error("dpi_alloc_handle 失败，错误码：" + std::to_string(err));
    }

    // 登录（连接）
    sdint4 rc = dpi_login(
        _conn,
        reinterpret_cast<utext*>(const_cast<char*>(user.c_str())), static_cast<ub4>(user.size()),
        reinterpret_cast<utext*>(const_cast<char*>(pass.c_str())), static_cast<ub4>(pass.size()),
        reinterpret_cast<utext*>(const_cast<char*>(connStr.c_str())), static_cast<ub4>(connStr.size()));
    if (rc != 0) {
        dpi_free(_conn);
        _conn = nullptr;
        throw std::runtime_error("dpi_login 失败，错误码：" + std::to_string(rc));
    }
}

void DamengConnection::Execute(const std::string& sql) {
    if (!IsOpen()) {
        throw std::runtime_error("连接未建立");
    }
    sdint4 rc = dpi_exec_direct(
        _conn,
        reinterpret_cast<utext*>(const_cast<char*>(sql.c_str())), static_cast<ub4>(sql.size()));
    if (rc != 0) {
        throw std::runtime_error("dpi_exec_direct 失败，错误码：" + std::to_string(rc));
    }
}

void DamengConnection::Close() {
    if (_conn != nullptr) {
        dpi_logoff(_conn);
        dpi_free(_conn);
        _conn = nullptr;
    }
}

bool DamengConnection::IsOpen() const {
    return _conn != nullptr;
}

}  // namespace pydcports
