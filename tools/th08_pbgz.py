#!/usr/bin/env python3
"""Minimal PBGZ archive reader for TH08's th08.dat.

Ported from the H700 port's src/pbg/PbgArchive.cpp, src/pbg/Lzss.cpp and the
FileSystem::Decrypt/TryDecryptFromTable helpers in src/Global.cpp so the
English asset generator can extract the user's original msg*.dat, end*.end
and other resources without Touhou Toolkit.
"""

import struct

LZSS_DICT_SIZE = 1 << 13

# (signature key byte, xor value, xor increment, chunk size, max bytes)
_DECRYPT_PARAMS = (
    (0x5D, 0x1B, 0x37, 0x0040, 0x2800),
    (0x74, 0x51, 0xE9, 0x0040, 0x3000),
    (0x71, 0xC1, 0x51, 0x1400, 0x2000),
    (0x8A, 0x03, 0x19, 0x1400, 0x7800),
    (0x95, 0xAB, 0xCD, 0x0200, 0x1000),
    (0xB7, 0x12, 0x34, 0x0400, 0x2800),
    (0x9D, 0x35, 0x97, 0x0080, 0x2800),
    (0xAA, 0x99, 0x37, 0x0400, 0x1000),
)


class _BitReader:
    def __init__(self, data: bytes):
        self.data = data
        self.pos = 0
        self.cur = 0
        self.mask = 0x80

    def flag(self) -> bool:
        if self.mask == 0x80:
            self.cur = self.data[self.pos] if self.pos < len(self.data) else 0
            self.pos += 1
            self.mask = 0x80
        bit = bool(self.cur & self.mask)
        self.mask >>= 1
        if self.mask == 0:
            self.mask = 0x80
        return bit

    def read(self, count: int) -> int:
        value = 0
        for _ in range(count):
            value = (value << 1) | (1 if self.flag() else 0)
        return value


def lzss_decompress(src: bytes, dst_len: int) -> bytes:
    br = _BitReader(src)
    dictionary = bytearray(LZSS_DICT_SIZE)
    out = bytearray()
    head = 1
    while True:
        if br.flag():
            b = br.read(8)
            dictionary[head] = b
            head = (head + 1) & (LZSS_DICT_SIZE - 1)
            out.append(b)
        else:
            offset = br.read(13)
            if offset == 0:
                break
            length = br.read(4) + 2
            for i in range(length + 1):
                b = dictionary[(offset + i) & (LZSS_DICT_SIZE - 1)]
                dictionary[head] = b
                head = (head + 1) & (LZSS_DICT_SIZE - 1)
                out.append(b)
    if len(out) < dst_len:
        out.extend(b"\0" * (dst_len - len(out)))
    return bytes(out[:dst_len])


def file_decrypt(data: bytes, xor_value: int, xor_inc: int, chunk_size: int, max_bytes: int) -> bytes:
    """Port of FileSystem::Decrypt from src/Global.cpp."""
    size = len(data)
    out = bytearray(size)
    num_unencrypted = 0
    if size % chunk_size < chunk_size // 4:
        num_unencrypted = size % chunk_size
    num_unencrypted += size & 1
    size -= num_unencrypted

    in_pos = 0
    out_pos = 0
    remaining = size
    budget = max_bytes
    while remaining > 0 and budget > 0:
        cs = chunk_size
        if remaining < cs:
            cs = remaining
        backup = out_pos

        oc = backup + cs - 1
        for _ in range((cs + 1) // 2):
            out[oc] = data[in_pos] ^ xor_value
            oc -= 2
            in_pos += 1
            xor_value = (xor_value + xor_inc) & 0xFF

        oc = backup + cs - 2
        for _ in range(cs // 2):
            out[oc] = data[in_pos] ^ xor_value
            oc -= 2
            in_pos += 1
            xor_value = (xor_value + xor_inc) & 0xFF

        remaining -= cs
        out_pos = backup + cs
        budget -= cs

    tail = remaining + num_unencrypted
    if tail > 0:
        out[out_pos:out_pos + tail] = data[in_pos:in_pos + tail]
    return bytes(out)


def decrypt_from_table(data: bytes) -> bytes:
    """Port of FileSystem::TryDecryptFromTable from src/Global.cpp."""
    if len(data) < 4 or data[0] != 0x65 or data[1] != 0x64 or data[2] != 0x7A:
        return data
    for index, (key, xor_value, xor_inc, chunk_size, max_bytes) in enumerate(_DECRYPT_PARAMS):
        expected = (key - (index << 4) - 0x10) & 0xFF
        if data[3] == expected:
            return file_decrypt(data[4:], xor_value, xor_inc, chunk_size, max_bytes)
    return data


class Archive:
    """Read-only view of a TH08 PBGZ archive, decrypting entries like FileSystem."""

    def __init__(self, path):
        self.path = str(path)
        with open(self.path, "rb") as f:
            self.data = f.read()
        if len(self.data) < 16 or self.data[:4] != b"PBGZ":
            raise ValueError(f"{self.path}: not a PBGZ archive")
        header = file_decrypt(self.data[4:16], 0x1B, 0x37, 12, 0x400)
        encoded_count, encoded_table_offset, encoded_table_size = struct.unpack("<iii", header)
        self.count = encoded_count - 123456
        self.file_table_offset = encoded_table_offset - 345678
        self.file_table_size = encoded_table_size - 567891
        if self.count <= 0 or not (16 <= self.file_table_offset < len(self.data)):
            raise ValueError(f"{self.path}: invalid PBGZ header")

        encrypted_table = self.data[self.file_table_offset:]
        table_stream = file_decrypt(encrypted_table, 0x3E, 0x9B, 0x80, 0x400)
        table = lzss_decompress(table_stream, self.file_table_size)

        self.entries = []
        pos = 0
        for _ in range(self.count):
            end = table.index(0, pos)
            name = table[pos:end].decode("cp932", errors="replace")
            pos = end + 1
            offset, size, meta = struct.unpack_from("<III", table, pos)
            pos += 12
            self.entries.append({
                "name": name,
                "offset": offset,
                "size": size,
                "meta": meta,
            })
        for index, entry in enumerate(self.entries):
            entry["next"] = (
                self.entries[index + 1]["offset"]
                if index + 1 < len(self.entries)
                else self.file_table_offset
            )

    def find(self, name: str):
        lname = name.lower()
        for entry in self.entries:
            if entry["name"].lower() == lname:
                return entry
        return None

    def read_entry(self, entry) -> bytes:
        raw = self.data[entry["offset"]:entry["next"]]
        decompressed = lzss_decompress(raw, entry["size"])
        return decrypt_from_table(decompressed)

    def read(self, name: str) -> bytes:
        entry = self.find(name)
        if entry is None:
            raise KeyError(name)
        return self.read_entry(entry)

    def read_optional(self, name: str):
        entry = self.find(name)
        return self.read_entry(entry) if entry is not None else None
