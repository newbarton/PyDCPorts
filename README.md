# PyDCPorts

通过 **pybind11** 把数据库连接能力暴露给 Python 的 C++ 库。

- 解密由 **Byeis.Data** 管理、加密后的连接串密文；
- 用对应数据库的 C/C++ 客户端库（libpq、mysqlclient、ODBC、DuckDB C API 等）建立连接；
- 把连接句柄 / 封装对象以 Python 对象形式返回。

## 使用场景：集中管理的数据连接平台

在集中管理数据连接的平台中，需要向 **Python 应用安全分发数据库连接串** 时，可采用如下策略：

1. **平台统一加密分发**：数据连接管理平台先识别 Python 用户身份，再按用户权限分发连接串；连接串中的关键信息（用户名、密码等）已由平台侧用 Byeis 规格加密为密文，明文永不落到用户侧。
2. **PyDCPorts 透明访问**：Python 应用拿到密文连接串后，用 PyDCPorts 解密并建立连接，即可像普通数据库驱动一样透明访问数据库 —— 适用于脚本、数据分析，也适用于 **Jupyter Notebook** 等交互式笔记本环境。
3. **Web 环境封装**：在集成的 Web 环境中，可将「取密文 → PyDCPorts 连接 → 执行 SQL」这套逻辑封装成更易用的后台服务/接口，前端与业务代码无需接触任何明文凭据。

```
┌────────────────────┐  按权限分发密文   ┌──────────────────────┐
│ 数据连接管理平台     │ ───────────────> │ Python 应用 / 笔记本  │
│ （统一加密用户名密码）│                  │  PyDCPorts 解密并连接 │
└────────────────────┘                  └──────────┬───────────┘
                                                   │ 透明访问
                                          ┌────────▼───────────┐
                                          │  数据库 (DuckDB/   │
                                          │  PostgreSQL/MySQL/ │
                                          │  ODBC/Dameng/...)  │
                                          └────────────────────┘
```

## 加密算法（必须与 .NET 端一致）

Byeis 的 `SecurityContext` 采用可插拔 `ISecurityAlgorithm`。本项目的解密实现遵循如下规格，与 .NET 端注册的算法保持一致：

| 项 | 规格 |
| --- | --- |
| 密码 | AES-256-CBC，PKCS7 填充 |
| 密钥 | `arrange(主密钥字节, 32)`（重复/截断到 32 字节） |
| IV | `arrange(UTF8(username.ToLower()), 16)` |
| 密文编码 | Byeis Safe Base64（字母表 `-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz~`） |

> `arrange(src, len)`：`src` 短则循环重复填满，长则截断前 `len` 字节。

**主密钥绝不硬编码**，由下面的 KeyProvider 提供。

---

## 密钥管理与存放（关键问题）

解密主密钥的存放，必须同时满足「安全」和「可由库使用者设置」。按安全性从低到高给出可选方案，并通过 `PYDC_KEY_PROVIDER` 环境变量切换：

### 1. 环境变量（默认，适合开发/简单部署）

```bash
export PYDC_KEY_PROVIDER=env
export PYDC_MASTER_KEY=base64:<32字节随机密钥的base64>
```

- 优点：跨平台、零依赖、易设置。
- 缺点：环境变量可能被同机其他进程读取（`/proc/<pid>/environ` 等）。

### 2. 密钥文件 + 严格权限（适合单机）

```bash
export PYDC_KEY_PROVIDER=file
export PYDC_KEY_FILE=/etc/pydcports/master.key   # 0600 权限
```

- 文件内容为 32 字节随机密钥（二进制或 hex）。
- 启动时校验权限（Unix 要求 `0600`/属主当前用户，否则拒绝）。

### 3. 系统密钥库（Windows DPAPI / macOS Keychain / Linux libsecret）

- **Windows**：`DpapiKeyProvider` —— 用 `CryptProtectData`（用户域）把密钥加密后存入文件，只有当前用户能解。
- **macOS**：Keychain Services。
- **Linux**：libsecret（Secret Service / GNOME Keyring）。

优点：密钥由 OS 加密保护，绑定登录用户；无需在环境变量/明文文件里暴露。

### 4. TPM（可信平台模块，高安全）

- 用 TPM 2.0 `Seal` 把密钥密封到特定 PCR（启动状态）上，只有同一台机器、同一可信启动状态才能解封。
- 适合需要「密钥不可导出、防离线复制」的生产环境。

### 5. 硬件加密模块（HSM）

- 密钥存在 HSM 内，解密也在 HSM 内完成，私钥永不出卡。成本最高、集成最复杂。

### 推荐分层策略

| 场景 | 方案 |
| --- | --- |
| 开发 / CI | 环境变量 |
| 单机生产（Windows） | DPAPI |
| 单机生产（Linux） | libsecret 或 0600 密钥文件 |
| 高安全 / 合规 | TPM 或 HSM |

**核心原则**：
1. 密钥**永不写入源码、永不提交到仓库**（`.gitignore` 已排除密钥文件与本地配置）。
2. 密钥提供器做成**可插拔接口** `IKeyProvider`，使用者可自定义（例如接入自己公司的 KMS）。
3. 提供 `PYDC_KEY_PROVIDER` 切换，不硬编码任何单一来源。

---

## 内存清理（解密后立即清零）

连接串解密后**立即使用**，用完立刻擦除，避免明文驻留内存：

- 明文连接串与密钥都存放在 `SecureBuffer` 中，析构时自动擦除。
- 擦除用 `SecureZeroMemory`（Windows）/ `explicit_bzero`（Unix），**不用** `memset`（会被编译器优化掉）。
- 解密后的明文**不写日志、不进异常消息、不跨模块传递**。

```cpp
SecureBuffer plain = decrypt(cipher, user);   // 解密
conn = duckdb_open(plain.data());              // 立即使用
plain.wipe();                                  // 用完立即清零
```

---

## 构建

依赖：CMake ≥ 3.20、pybind11、OpenSSL（libcrypto）、目标数据库客户端库。

支持的连接后端（可按需开关）：

| 后端 | kind | 客户端库 | 对应 Python 生态 |
| --- | --- | --- | --- |
| DuckDB | `duckdb` | DuckDB C API（`duckdb.h` + `libduckdb`） | — |
| PostgreSQL | `postgres` | libpq（`libpq-fe.h` + `libpq`） | psycopg2 / psycopg 底层 |
| KingbaseES | `kingbase` / `kingbasees` | libkingbase / ksclient（专用客户端库，API 与 libpq 一致） | — |
| MySQL | `mysql` | libmysqlclient（`mysql.h` + `libmysqlclient`） | mysqlclient / PyMySQL 底层 |
| ODBC | `odbc` | ODBC C API（`sql.h` + unixODBC/odbc32） | pyodbc 底层 |
| Dameng | `dameng` | 达梦 DPI（`dpi.h` + `libdmdpi.so` / `dmdpi.dll`） | — |

```bash
cmake -B build -DPYDCPORTS_WITH_DUCKDB=ON
# 需要其它后端时追加：-DPYDCPORTS_WITH_POSTGRES=ON -DPYDCPORTS_WITH_MYSQL=ON -DPYDCPORTS_WITH_ODBC=ON
cmake --build build
# 产物：build/pydcports.<pyd>
```

> 未安装某客户端库时，用 `-DPYDCPORTS_WITH_XXX=OFF` 关闭对应后端（解密核心不依赖它们）。

## Python 示例

```bash
export PYDC_MASTER_KEY=base64:...
python python/demo_duckdb.py
```

见 `python/demo_duckdb.py`（DuckDB）。PostgreSQL 用法相同，`kind` 改为 `"postgres"`、连接串为 libpq conninfo（`host=... port=... dbname=... user=... password=...`）。
