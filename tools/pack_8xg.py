#!/usr/bin/env python3
"""
Pack one or more TI-84 Plus CE files (.8xp, .8xv, .8xg) into a single
checksum-verified **TI83F* group file (.8xg).

Usage:
    python3 tools/pack_8xg.py bin/ASGORE.8xg bin/ASGORE.8xp bin/ASGDAT.8xv
"""

import struct
import sys
from pathlib import Path

SIG = b"**TI83F*"
PAD = b"\x1a\x0a\x00"


def parse_entries(raw: bytes, label: str):
    if len(raw) < 57 or raw[:8] != SIG:
        raise ValueError(f"{label}: invalid **TI83F* signature")
    data_len = struct.unpack_from("<H", raw, 53)[0]
    end = 55 + data_len
    if end + 2 > len(raw):
        raise ValueError(f"{label}: truncated data section")
    expected = sum(raw[55:end]) & 0xFFFF
    actual = struct.unpack_from("<H", raw, end)[0]
    if expected != actual:
        raise ValueError(f"{label}: checksum mismatch (got 0x{actual:04X}, expected 0x{expected:04X})")

    entries = []
    pos = 55
    while pos + 17 <= end:
        hdr_len, var_len = struct.unpack_from("<HH", raw, pos)
        type_id = raw[pos + 4]
        name = raw[pos + 5 : pos + 13]
        hdr_size = 15 if hdr_len == 0x000B else 17
        version = raw[pos + 13] if hdr_len == 0x000D else 0
        flags = raw[pos + 14] if hdr_len == 0x000D else 0
        payload_start = pos + hdr_size
        inner_len = struct.unpack_from("<H", raw, payload_start)[0]
        payload = raw[payload_start + 2 : payload_start + 2 + inner_len]
        entries.append((type_id, name, version, flags, payload))
        pos = payload_start + 2 + inner_len
    return entries


def build_group(entries, comment: str = "Asgore CE - TI-84 Plus CE OS 5.8+") -> bytes:
    data = bytearray()
    for type_id, name, version, flags, payload in entries:
        var_len = 2 + len(payload)
        padded_name = name[:8].ljust(8, b"\x00")
        data += struct.pack("<HHB", 0x000D, var_len, type_id)
        data += padded_name
        data += struct.pack("<BBH", version, flags, var_len)
        data += struct.pack("<H", len(payload))
        data += payload

    checksum = sum(data) & 0xFFFF
    comment_bytes = comment.encode("ascii", "ignore")[:42].ljust(42, b"\x00")
    header = SIG + PAD + comment_bytes + struct.pack("<H", len(data))
    return bytes(header) + bytes(data) + struct.pack("<H", checksum)


def main():
    if len(sys.argv) < 3:
        print("Usage: pack_8xg.py <output.8xg> <input1> [input2 ...]")
        sys.exit(1)

    out_path = Path(sys.argv[1])
    collected = []
    for arg in sys.argv[2:]:
        p = Path(arg)
        if not p.exists():
            print(f"Skipping missing file: {p}")
            continue
        collected.extend(parse_entries(p.read_bytes(), str(p)))

    if not collected:
        print("Error: no valid TI variables found to pack.")
        sys.exit(1)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    result = build_group(collected)
    out_path.write_bytes(result)
    checksum = struct.unpack_from("<H", result, len(result) - 2)[0]
    print(f"Packed {len(collected)} entries -> {out_path} ({len(result)} bytes, checksum 0x{checksum:04X})")


if __name__ == "__main__":
    main()
