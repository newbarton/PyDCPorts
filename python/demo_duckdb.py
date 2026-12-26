"""通过 PyDCPorts 访问 DuckDB 的示范。

流程：
1. 从环境变量 PYDC_MASTER_KEY 读取主密钥（绝不硬编码）。
2. 用 Byeis 规格加密一个 DuckDB 连接串（模拟 .NET 端产出密文）。
3. 调用 pydcports.connect 解密并建立连接。
4. 执行 SQL。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))

import pydcports  # noqa: E402  (编译后的扩展模块)
from byeis_crypto import encrypt_connection_string, parse_master_key  # noqa: E402


def main() -> None:
    master_key = parse_master_key(os.environ.get("PYDC_MASTER_KEY"))

    # 1. 模拟 Byeis.Data 侧：加密 DuckDB 连接串
    username = "demo"
    plain_conn = "Data Source=:memory:"  # DuckDB 内存库；也可改为文件路径
    encrypted = encrypt_connection_string(master_key, username, plain_conn)
    print(f"加密后的连接串：{encrypted[:24]}...")

    # 2. 交给 PyDCPorts 解密并建立连接（密钥由 C++ 端 KeyProvider 从环境变量读取）
    conn = pydcports.connect(kind="duckdb", username=username, encrypted=encrypted)

    # 3. 执行 SQL
    conn.execute("CREATE TABLE t(id INTEGER, name VARCHAR)")
    conn.execute("INSERT INTO t VALUES (1, 'hello'), (2, 'byeis')")
    print("已建表并插入数据")

    conn.close()
    print("连接已关闭")


if __name__ == "__main__":
    if "PYDC_MASTER_KEY" not in os.environ:
        from byeis_crypto import generate_master_key

        print("请先设置主密钥，例如：")
        print(f"  export PYDC_MASTER_KEY='{generate_master_key()}'")
        sys.exit(1)
    main()
