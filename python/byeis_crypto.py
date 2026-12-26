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


def safe_base64_decode(text: str) -> bytes:
    """Byeis Safe Base64 解码（尾部 ~ 为填充）。"""
    value = {}
    for i, c in enumerate(ALPHABET):
        value[c] = i
    n = len(text)
    while n > 0 and text[n - 1] == "~":
        n -= 1
    out = bytearray(n * 6 // 8)
    index = pos = 0
    remain = n % 4
    while index < n - remain:
        buf = [value[text[index + i]] for i in range(4)]
        out[pos] = (buf[0] << 2) | (buf[1] >> 4)
        out[pos + 1] = ((buf[1] & 15) << 4) | (buf[2] >> 2)
        out[pos + 2] = ((buf[2] & 3) << 6) | buf[3]
        index += 4
        pos += 3
    if remain == 2:
        buf = [value[text[index + i]] for i in range(2)]
        out[pos] = (buf[0] << 2) | (buf[1] >> 4)
    elif remain == 3:
        buf = [value[text[index + i]] for i in range(3)]
        out[pos] = (buf[0] << 2) | (buf[1] >> 4)
        out[pos + 1] = (buf[1] << 4) | (buf[2] >> 2)
    return bytes(out)


def decrypt_connection_string(master_key: bytes, username: str, ciphertext: str) -> str:
    """按 Byeis 规格解密（与 PyDCPorts C++ 端一致）。"""
    key = arrange(master_key, 32)
    iv = arrange(username.lower().encode("utf-8"), 16)

    raw = safe_base64_decode(ciphertext)
    decryptor = Cipher(algorithms.AES(key), modes.CBC(iv)).decryptor()
    padded = decryptor.update(raw) + decryptor.finalize()

    unpadder = PKCS7(128).unpadder()
    plain = unpadder.update(padded) + unpadder.finalize()
    return plain.decode("utf-8")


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
