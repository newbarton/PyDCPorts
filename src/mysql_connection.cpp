#include "mysql_connection.h"

#include <mysql.h>

#include <stdexcept>
#include <string>

#include "conn_string.h"

namespace pydcports {

MySqlConnection::MySqlConnection() = default;

MySqlConnection::~MySqlConnection() {
    Close();
}

void MySqlConnection::Connect(const std::string& connectionString) {
    Close();
    auto map = ParseConnString(connectionString);

    std::string host = GetValue(map, {"server", "host", "data source"});
    std::string user = GetValue(map, {"uid", "user", "user id"});
    std::string pass = GetValue(map, {"pwd", "password"});
    std::string db = GetValue(map, {"database", "db", "initial catalog"});
    std::string portStr = GetValue(map, {"port"});
    unsigned int port = portStr.empty() ? 0 : static_cast<unsigned int>(std::stoul(portStr));

    _mysql = mysql_init(nullptr);
    if (_mysql == nullptr) {
        throw std::runtime_error("mysql_init 失败");
    }

    if (mysql_real_connect(_mysql, host.empty() ? nullptr : host.c_str(),
                           user.empty() ? nullptr : user.c_str(),
                           pass.empty() ? nullptr : pass.c_str(),
                           db.empty() ? nullptr : db.c_str(),
                           port, nullptr, 0) == nullptr) {
        std::string err = mysql_error(_mysql);
        mysql_close(_mysql);
        _mysql = nullptr;
        throw std::runtime_error("mysql_real_connect 失败: " + err);
    }
}

void MySqlConnection::Execute(const std::string& sql) {
    if (!IsOpen()) {
        throw std::runtime_error("连接未建立");
    }
    if (mysql_query(_mysql, sql.c_str()) != 0) {
        throw std::runtime_error(mysql_error(_mysql));
    }
}

void MySqlConnection::Close() {
    if (_mysql != nullptr) {
        mysql_close(_mysql);
        _mysql = nullptr;
    }
}

bool MySqlConnection::IsOpen() const {
    return _mysql != nullptr;
}

}  // namespace pydcports
