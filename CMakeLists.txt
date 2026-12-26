cmake_minimum_required(VERSION 3.20)
project(pydcports LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- pybind11 ----
find_package(pybind11 CONFIG QUIET)
if(NOT pybind11_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        GIT_TAG v2.13.6
    )
    FetchContent_MakeAvailable(pybind11)
endif()

# ---- OpenSSL（AES-CBC 解密）----
find_package(OpenSSL REQUIRED)

# ---- 各数据库后端（按需开启）----
option(PYDCPORTS_WITH_DUCKDB "Build the DuckDB backend" ON)
option(PYDCPORTS_WITH_POSTGRES "Build the PostgreSQL (libpq) backend" OFF)
option(PYDCPORTS_WITH_KINGBASE "Build the KingbaseES (libkingbase) backend" OFF)
option(PYDCPORTS_WITH_DAMENG "Build the Dameng (DPI) backend" OFF)
option(PYDCPORTS_WITH_MYSQL "Build the MySQL (libmysqlclient) backend" OFF)
option(PYDCPORTS_WITH_ODBC "Build the generic ODBC backend" OFF)

if(PYDCPORTS_WITH_DUCKDB)
    find_path(DUCKDB_INCLUDE_DIR duckdb.h)
    find_library(DUCKDB_LIBRARY duckdb)
    if(NOT DUCKDB_INCLUDE_DIR OR NOT DUCKDB_LIBRARY)
        message(FATAL_ERROR "未找到 DuckDB C 库。请安装 libduckdb 并设置 DUCKDB_INCLUDE_DIR/DUCKDB_LIBRARY，或 -DPYDCPORTS_WITH_DUCKDB=OFF。")
    endif()
endif()

if(PYDCPORTS_WITH_POSTGRES)
    find_path(POSTGRESQL_INCLUDE_DIR libpq-fe.h)
    find_library(POSTGRESQL_LIBRARY pq)
    if(NOT POSTGRESQL_INCLUDE_DIR OR NOT POSTGRESQL_LIBRARY)
        message(FATAL_ERROR "未找到 libpq。请安装 libpq-dev 并设置 POSTGRESQL_INCLUDE_DIR/POSTGRESQL_LIBRARY，或 -DPYDCPORTS_WITH_POSTGRES=OFF。")
    endif()
endif()

if(PYDCPORTS_WITH_KINGBASE)
    find_path(KINGBASE_INCLUDE_DIR libpq-fe.h)
    find_library(KINGBASE_LIBRARY kingbase)
    if(NOT KINGBASE_INCLUDE_DIR OR NOT KINGBASE_LIBRARY)
        message(FATAL_ERROR "未找到 libkingbase。请安装金仓客户端库并设置 KINGBASE_INCLUDE_DIR/KINGBASE_LIBRARY，或 -DPYDCPORTS_WITH_KINGBASE=OFF。")
    endif()
endif()

if(PYDCPORTS_WITH_DAMENG)
    find_path(DAMENG_INCLUDE_DIR dpi.h)
    find_library(DAMENG_LIBRARY dmdpi)
    if(NOT DAMENG_INCLUDE_DIR OR NOT DAMENG_LIBRARY)
        message(FATAL_ERROR "未找到达梦 DPI。请安装达梦客户端 SDK 并设置 DAMENG_INCLUDE_DIR/DAMENG_LIBRARY，或 -DPYDCPORTS_WITH_DAMENG=OFF。")
    endif()
endif()

if(PYDCPORTS_WITH_MYSQL)
    find_path(MYSQL_INCLUDE_DIR mysql.h)
    find_library(MYSQL_LIBRARY mysqlclient)
    if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_LIBRARY)
        message(FATAL_ERROR "未找到 libmysqlclient。请安装 libmysqlclient-dev 并设置 MYSQL_INCLUDE_DIR/MYSQL_LIBRARY，或 -DPYDCPORTS_WITH_MYSQL=OFF。")
    endif()
endif()

if(PYDCPORTS_WITH_ODBC)
    find_path(ODBC_INCLUDE_DIR sql.h)
    if(WIN32)
        find_library(ODBC_LIBRARY odbc32)
    else()
        find_library(ODBC_LIBRARY odbc)
    endif()
    if(NOT ODBC_INCLUDE_DIR OR NOT ODBC_LIBRARY)
        message(FATAL_ERROR "未找到 ODBC。请安装 unixODBC 并设置 ODBC_INCLUDE_DIR/ODBC_LIBRARY，或 -DPYDCPORTS_WITH_ODBC=OFF。")
    endif()
endif()

# ---- 核心源码（始终编译）----
set(PYDC_SOURCES
    src/module.cpp
    src/key_provider.cpp
    src/crypto.cpp
    src/db_connection.cpp
)
if(PYDCPORTS_WITH_DUCKDB)
    list(APPEND PYDC_SOURCES src/duckdb_connection.cpp)
endif()
if(PYDCPORTS_WITH_POSTGRES)
    list(APPEND PYDC_SOURCES src/postgres_connection.cpp)
endif()
if(PYDCPORTS_WITH_KINGBASE)
    list(APPEND PYDC_SOURCES src/kingbase_connection.cpp)
endif()
if(PYDCPORTS_WITH_DAMENG)
    list(APPEND PYDC_SOURCES src/dameng_connection.cpp)
endif()
if(PYDCPORTS_WITH_MYSQL)
    list(APPEND PYDC_SOURCES src/mysql_connection.cpp)
endif()
if(PYDCPORTS_WITH_ODBC)
    list(APPEND PYDC_SOURCES src/odbc_connection.cpp)
endif()

pybind11_add_module(pydcports ${PYDC_SOURCES})

target_include_directories(pydcports PRIVATE src)
target_link_libraries(pydcports PRIVATE OpenSSL::Crypto)

if(PYDCPORTS_WITH_DUCKDB)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_DUCKDB=1)
    target_include_directories(pydcports PRIVATE ${DUCKDB_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${DUCKDB_LIBRARY})
endif()
if(PYDCPORTS_WITH_POSTGRES)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_POSTGRES=1)
    target_include_directories(pydcports PRIVATE ${POSTGRESQL_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${POSTGRESQL_LIBRARY})
endif()
if(PYDCPORTS_WITH_KINGBASE)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_KINGBASE=1)
    target_include_directories(pydcports PRIVATE ${KINGBASE_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${KINGBASE_LIBRARY})
endif()
if(PYDCPORTS_WITH_DAMENG)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_DAMENG=1)
    target_include_directories(pydcports PRIVATE ${DAMENG_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${DAMENG_LIBRARY})
endif()
if(PYDCPORTS_WITH_MYSQL)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_MYSQL=1)
    target_include_directories(pydcports PRIVATE ${MYSQL_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${MYSQL_LIBRARY})
endif()
if(PYDCPORTS_WITH_ODBC)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_ODBC=1)
    target_include_directories(pydcports PRIVATE ${ODBC_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${ODBC_LIBRARY})
endif()

# 编译选项
if(MSVC)
    target_compile_options(pydcports PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(pydcports PRIVATE -Wall -Wextra)
endif()
