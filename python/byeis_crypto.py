"""与 Byeis .NET 端 SecurityContext 加密规格一致的 Python 实现（仅用于演示/测试加密侧）。"""
import base64
import os
from typing import Optional

from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.padding import PKCS7

ALPHABET = "-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz~"


def arrange(data: bytes, length: int) -> bytes:
    """src 短则循环重复填满，长则截断前 length 字节（与 .NET ArrangeBytes 一致）。"""
    if not data:
        raise ValueError("arrange: 空源")
    return (data * ((length + len(data) - 1) // len(data)))[:length]


def safe_base64_encode(data: bytes) -> str:
    """Byeis Safe Base64 编码（字母表含 - _ ~）。"""
    out = []
    i, n = 0, len(data)
    while i + 3 <= n:
        b = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2]
        out += [
            ALPHABET[(b >> 18) & 63],
            ALPHABET[(b >> 12) & 63],
            ALPHABET[(b >> 6) & 63],
            ALPHABET[b & 63],
        ]
        i += 3
    remain = n - i
    if remain == 1:
        b = data[i]
        out += [ALPHABET[(b >> 2) & 63], ALPHABET[(b & 3) << 4], "~", "~"]
    elif remain == 2:
        b = (data[i] << 8) | data[i + 1]
        out += [
            ALPHABET[(b >> 10) & 63],
            ALPHABET[(b >> 4) & 63],
            ALPHABET[(b & 15) << 2],
            "~",
        ]
    return "".join(out)


def encrypt_connection_string(master_key: bytes, username: str, plaintext: str) -> str:
    """按 Byeis 规格加密连接串（AES-256-CBC + PKCS7，密钥=arrange(masterKey,32)，IV=arrange(UTF8(username.lower()),16)）。"""
    key = arrange(master_key, 32)
    iv = arrange(username.lower().encode("utf-8"), 16)

    padder = PKCS7(128).padder()
    padded = padder.update(plaintext.encode("utf-8")) + padder.finalize()

    encryptor = Cipher(algorithms.AES(key), modes.CBC(iv)).encryptor()
    ciphertext = encryptor.update(padded) + encryptor.finalize()

    return safe_base64_encode(ciphertext)


def parse_master_key(text: Optional[str]) -> bytes:
    """解析 PYDC_MASTER_KEY 环境变量的值（支持 base64: / hex: / 裸 hex）。"""
    if not text:
        raise RuntimeError("未设置 PYDC_MASTER_KEY")
    if text.startswith("base64:"):
        return base64.b64decode(text[len("base64:"):])
    if text.startswith("hex:"):
        return bytes.fromhex(text[len("hex:"):])
    return bytes.fromhex(text)


def generate_master_key() -> str:
    """生成一个随机 32 字节主密钥（hex 形式），供首次设置使用。"""
    return "hex:" + os.urandom(32).hex()
