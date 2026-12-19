#!/usr/bin/env python3
"""Emit the Metal Shading Language text of the observer query as a C++ raw string literal.

The Metal host compiles exactly the text of native/liquidlight_query.h (with native/liquidlight_tables.h inlined
in place of its #include line), so the GPU kernel and the C11 core share one source for the K-step query.

Usage: python3 -I tools/make_msl_inc.py native/liquidlight_query.h native/liquidlight_tables.h > build/liquidlight_query_msl.inc
"""
import sys


def main() -> int:
    query = open(sys.argv[1], encoding="utf-8").read()
    tables = open(sys.argv[2], encoding="utf-8").read()
    needle = '#include "liquidlight_tables.h"'
    if query.count(needle) != 1:
        raise SystemExit("expected exactly one tables include in the query header")
    text = query.replace(needle, tables)
    if ')LLQ"' in text:
        raise SystemExit("raw string delimiter appears in the source")
    sys.stdout.write('R"LLQ(\n' + text + '\n)LLQ"\n')
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
