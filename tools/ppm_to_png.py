#!/usr/bin/env python3
"""Convert a binary PPM (P6) to PNG with the standard library only. Usage: ppm_to_png.py in.ppm out.png [scale_div]"""
import struct
import sys
import zlib


def main() -> int:
    data = open(sys.argv[1], "rb").read()
    parts = data.split(b"\n", 3)
    w, h = (int(v) for v in parts[1].split())
    rgb = parts[3]
    div = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    if div > 1:
        ow, oh = w // div, h // div
        rows = []
        for y in range(oh):
            row = bytearray()
            for x in range(ow):
                acc = [0, 0, 0]
                for dy in range(div):
                    base = ((y * div + dy) * w + x * div) * 3
                    for dx in range(div):
                        for c in range(3):
                            acc[c] += rgb[base + dx * 3 + c]
                row += bytes(v // (div * div) for v in acc)
            rows.append(bytes(row))
        w, h = ow, oh
    else:
        rows = [rgb[y * w * 3:(y + 1) * w * 3] for y in range(h)]
    raw = b"".join(b"\x00" + r for r in rows)

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) \
        + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    open(sys.argv[2], "wb").write(png)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
