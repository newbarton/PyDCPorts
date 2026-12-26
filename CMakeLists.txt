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

pybind11_add_module(pydcports
    src/module.cpp
    src/key_provider.cpp
    src/crypto.cpp
    src/duckdb_connection.cpp
)

target_include_directories(pydcports PRIVATE src)
target_link_libraries(pydcports PRIVATE OpenSSL::Crypto)

if(PYDCPORTS_WITH_DUCKDB)
    target_compile_definitions(pydcports PRIVATE PYDC_WITH_DUCKDB=1)
    target_include_directories(pydcports PRIVATE ${DUCKDB_INCLUDE_DIR})
    target_link_libraries(pydcports PRIVATE ${DUCKDB_LIBRARY})
endif()

# 支持多平台下安装到 site-packages
if(MSVC)
    target_compile_options(pydcports PRIVATE /W4 /EHsc)
else()
    target_compile_options(pydcports PRIVATE -Wall -Wextra)
endif()
