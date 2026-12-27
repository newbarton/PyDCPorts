#include "odbc_connection.h"

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <stdexcept>
#include <string>

namespace pydcports {

namespace {
void ThrowOdbcError(SQLSMALLINT handleType, SQLHANDLE handle, const char* what) {
    SQLWCHAR state[6];
    SQLINTEGER native;
    SQLWCHAR msg[SQL_MAX_MESSAGE_LENGTH];
    SQLSMALLINT len;
    // 用宽字符版 SQLGetDiagRecW（UTF-16），避免 ANSI 版在中文系统返回 GBK 导致乱码
    if (SQLGetDiagRecW(handleType, handle, 1, state, &native, msg, SQL_MAX_MESSAGE_LENGTH, &len) == SQL_SUCCESS) {
        // UTF-16 -> UTF-8，便于 pybind11 正确传给 Python
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, msg, len, nullptr, 0, nullptr, nullptr);
        std::string utf8Msg;
        if (utf8Len > 0) {
            utf8Msg.resize(static_cast<size_t>(utf8Len));
            WideCharToMultiByte(CP_UTF8, 0, msg, len, &utf8Msg[0], utf8Len, nullptr, nullptr);
        }
        throw std::runtime_error(std::string(what) + ": " + utf8Msg);
    }
    throw std::runtime_error(what);
}
}  // namespace

OdbcConnection::OdbcConnection() = default;

OdbcConnection::~OdbcConnection() {
    Close();
}

void OdbcConnection::Connect(const std::string& connectionString) {
    Close();

    if (SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &_henv) != SQL_SUCCESS) {
        _henv = nullptr;
        throw std::runtime_error("SQLAllocHandle(ENV) 失败");
    }
    SQLSetEnvAttr(_henv, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0);

    if (SQLAllocHandle(SQL_HANDLE_DBC, _henv, &_hdbc) != SQL_SUCCESS) {
        _hdbc = nullptr;
        ThrowOdbcError(SQL_HANDLE_ENV, _henv, "SQLAllocHandle(DBC) 失败");
    }

    // 解密后的明文即 ODBC 连接串（Driver={...};Server=...;Database=...;Uid=...;Pwd=...）
    SQLCHAR out[1024];
    SQLSMALLINT outLen = 0;
    if (SQLDriverConnect(_hdbc, nullptr,
                         reinterpret_cast<SQLCHAR*>(const_cast<char*>(connectionString.c_str())), SQL_NTS,
                         out, sizeof(out), &outLen, SQL_DRIVER_NOPROMPT) != SQL_SUCCESS) {
        ThrowOdbcError(SQL_HANDLE_DBC, _hdbc, "SQLDriverConnect 失败");
    }
}

void OdbcConnection::Execute(const std::string& sql) {
    if (!IsOpen()) {
        throw std::runtime_error("连接未建立");
    }
    SQLHANDLE hstmt = nullptr;
    if (SQLAllocHandle(SQL_HANDLE_STMT, _hdbc, &hstmt) != SQL_SUCCESS) {
        ThrowOdbcError(SQL_HANDLE_DBC, _hdbc, "SQLAllocHandle(STMT) 失败");
    }
    SQLRETURN rc = SQLExecDirect(hstmt, reinterpret_cast<SQLCHAR*>(const_cast<char*>(sql.c_str())), SQL_NTS);
    if (rc != SQL_SUCCESS && rc != SQL_NO_DATA) {
        ThrowOdbcError(SQL_HANDLE_STMT, hstmt, "SQLExecDirect 失败");
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
}

void OdbcConnection::Close() {
    if (_hdbc != nullptr) {
        SQLDisconnect(_hdbc);
        SQLFreeHandle(SQL_HANDLE_DBC, _hdbc);
        _hdbc = nullptr;
    }
    if (_henv != nullptr) {
        SQLFreeHandle(SQL_HANDLE_ENV, _henv);
        _henv = nullptr;
    }
}

bool OdbcConnection::IsOpen() const {
    return _hdbc != nullptr;
}

}  // namespace pydcports
