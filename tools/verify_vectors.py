#!/usr/bin/env python3
"""Differential check of the core's SHA-256, SipHash-2-4-128 and Merkle16 against independent oracles.

SHA-256 and the Merkle root are recomputed with Python hashlib. SipHash-2-4-128 is recomputed with the
OpenSSL 3 command line (`openssl mac ... SIPHASH`). The core's values come from `test_core --vectors`.

Usage: python3 -I tools/verify_vectors.py <path-to-test_core> <path-to-openssl> <scratch-dir>
"""
import hashlib
import os
import subprocess
import sys


def main() -> int:
    test_bin, openssl, scratch = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(scratch, exist_ok=True)
    msg = bytes(((i * 7 + 3) & 0xFF) for i in range(200))
    key_hex = "000102030405060708090a0b0c0d0e0f"
    out = subprocess.run([test_bin, "--vectors"], capture_output=True, text=True, check=True).stdout
    checked = 0
    failed = 0
    for line in out.splitlines():
        kind, length, got = line.split()
        n = int(length)
        if kind == "sha256":
            want = hashlib.sha256(msg[:n]).hexdigest()
        elif kind == "merkle16":
            chunk = (n + 15) // 16
            level = []
            for i in range(16):
                off = i * chunk
                take = (chunk if off + chunk <= n else n - off) if off < n else 0
                level.append(hashlib.sha256(msg[off:off + take] if take else b"").digest())
            while len(level) > 1:
                level = [hashlib.sha256(level[2 * i] + level[2 * i + 1]).digest() for i in range(len(level) // 2)]
            want = level[0].hex()
        elif kind == "siphash128":
            path = os.path.join(scratch, "vector-%d.bin" % n)
            with open(path, "wb") as fh:
                fh.write(msg[:n])
            res = subprocess.run([openssl, "mac", "-macopt", "hexkey:" + key_hex, "-macopt", "size:16",
                                  "-in", path, "SIPHASH"], capture_output=True, text=True, check=True)
            want = res.stdout.strip().lower()
            os.remove(path)
        else:
            continue
        checked += 1
        if want != got:
            failed += 1
            print("state_mismatch %s len=%d core=%s oracle=%s" % (kind, n, got, want))
    print("VECTORS checked=%d failed=%d oracle_sha256=hashlib oracle_siphash=%s" % (
        checked, failed, subprocess.run([openssl, "version"], capture_output=True, text=True).stdout.strip()))
    return 1 if failed or checked == 0 else 0


if __name__ == "__main__":
    raise SystemExit(main())
