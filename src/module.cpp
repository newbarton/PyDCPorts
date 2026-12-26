#include <memory>
#include <string>

#include <pybind11/pybind11.h>

#include "crypto.h"
#include "db_connection.h"
#include "key_provider.h"

namespace py = pybind11;

namespace pydcports {

// 面向 Python 的连接句柄包装。
class ConnectionHandle {
public:
    explicit ConnectionHandle(std::unique_ptr<DbConnection> conn) : _conn(std::move(conn)) {}

    void Execute(const std::string& sql) { _conn->Execute(sql); }
    void Close() { _conn->Close(); }

private:
    std::unique_ptr<DbConnection> _conn;
};

// 解密连接串并建立连接。
std::unique_ptr<ConnectionHandle> Connect(const std::string& kind,
                                          const std::string& username,
                                          const std::string& encrypted) {
    // 1. 从密钥提供器取主密钥（不硬编码）
    SecureBuffer masterKey = CreateKeyProvider()->GetMasterKey();

    // 2. 解密连接串
    SecureBuffer plain = DecryptConnectionString(masterKey, username, encrypted);

    // 3. 立即使用：交给客户端库建立连接
    std::string connStr = plain.to_string();
    plain.wipe();

    auto conn = CreateConnection(kind);
    conn->Connect(connStr);

    // 尽力擦除 std::string 中的明文（std::string 无标准擦除接口，这里尽力而为）
    if (!connStr.empty()) {
        for (char& c : connStr) c = '\0';
    }

    return std::make_unique<ConnectionHandle>(std::move(conn));
}

}  // namespace pydcports

PYBIND11_MODULE(pydcports, m) {
    m.doc() = "PyDCPorts: 解密 Byeis 连接串并通过数据库 C/C++ 客户端库建立连接";

    py::class_<pydcports::ConnectionHandle>(m, "Connection")
        .def("execute", &pydcports::ConnectionHandle::Execute, py::arg("sql"),
             "执行 SQL")
        .def("close", &pydcports::ConnectionHandle::Close, "关闭连接");

    m.def("connect",
          [](const std::string& kind, const std::string& username,
             const std::string& encrypted) {
              return pydcports::Connect(kind, username, encrypted);
          },
          py::arg("kind"), py::arg("username"), py::arg("encrypted"),
          "解密连接串并建立数据库连接。kind 目前支持 'duckdb'。");

    m.def("decrypt",
          [](const std::string& username, const std::string& encrypted) {
              pydcports::SecureBuffer masterKey = pydcports::CreateKeyProvider()->GetMasterKey();
              pydcports::SecureBuffer plain = pydcports::DecryptConnectionString(masterKey, username, encrypted);
              std::string result = plain.to_string();
              plain.wipe();
              return result;
          },
          py::arg("username"), py::arg("encrypted"),
          "解密连接串（不建立连接），用于验证或单独解密。");
}
