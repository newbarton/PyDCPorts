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

# ---- DuckDB（可选）----
option(PYDCPORTS_WITH_DUCKDB "Build the DuckDB connection backend" ON)
if(PYDCPORTS_WITH_DUCKDB)
    find_path(DUCKDB_INCLUDE_DIR duckdb.h)
    find_library(DUCKDB_LIBRARY duckdb)
    if(NOT DUCKDB_INCLUDE_DIR OR NOT DUCKDB_LIBRARY)
        message(FATAL_ERROR
            "未找到 DuckDB C 库。请安装 libduckdb 并设置 DUCKDB_INCLUDE_DIR / DUCKDB_LIBRARY，"
            "或关闭 -DPYDCPORTS_WITH_DUCKDB=OFF。")
    endif()
endif()

# ---- PostgreSQL / libpq（可选，等价 psycopg2 / psycopg 底层）----
option(PYDCPORTS_WITH_POSTGRES "Build the PostgreSQL (libpq) connection backend" ON)
if(PYDCPORTS_WITH_POSTGRES)
    find_path(POSTGRESQL_INCLUDE_DIR libpq-fe.h)
    find_library(POSTGRESQL_LIBRARY pq)
    if(NOT POSTGRESQL_INCLUDE_DIR OR NOT POSTGRESQL_LIBRARY)
        message(FATAL_ERROR
            "未找到 libpq。请安装 libpq-dev 并设置 POSTGRESQL_INCLUDE_DIR / POSTGRESQL_LIBRARY，"
            "或关闭 -DPYDCPORTS_WITH_POSTGRES=OFF。")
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

# 编译选项
if(MSVC)
    target_compile_options(pydcports PRIVATE /W4 /EHsc)
else()
    target_compile_options(pydcports PRIVATE -Wall -Wextra)
endif()
