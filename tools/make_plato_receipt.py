#!/usr/bin/env python3
"""Assemble receipts/PLATO-EXPLORATION-RECEIPT.json.

Inputs (all produced by `make plato-run`):
  build/plato-o3.json, build/plato-o0.json   receipts written by the runner at -O3 and -O0
  build/plato-o3.txt,  build/plato-o0.txt    transcripts
  build/capsule/capsule-check.json           local contract check of the worked capsule
The receipt embeds the -O3 exploration document unchanged and records whether the -O0 outputs are byte-identical.
"""
import hashlib
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def raw(rel):
    with open(os.path.join(ROOT, rel), "rb") as fh:
        return fh.read()


def sha(rel):
    return hashlib.sha256(raw(rel)).hexdigest()


def main() -> int:
    ex = json.loads(raw("build/plato-o3.json"))
    same = raw("build/plato-o3.json") == raw("build/plato-o0.json") and raw("build/plato-o3.txt") == raw("build/plato-o0.txt")
    cap = json.loads(raw("build/capsule/capsule-check.json"))
    sources = ["tests/plato_liquidlight_explore.c", "native/liquidlight_core.c", "native/liquidlight_core.h", "native/liquidlight_query.h",
               "native/liquidlight_tables.h", "build/plato_liquidlight_explore_o3", "build/plato_liquidlight_explore_o0",
               "plato/capsules/c95-liquidlight-slab-exchange.kernel.c", "plato/capsules/c95-liquidlight-slab-exchange.harness.c",
               "plato/capsules/c95-liquidlight-slab-exchange.contract.json"]
    receipt = {
        "schema": "liquidlight.plato-exploration.receipt.v0",
        "provenance_tag": "measured",
        "document": "spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md",
        "runner": "tests/plato_liquidlight_explore.c",
        "o0_o3_byte_identical": same,
        "transcript_sha256": sha("build/plato-o3.txt"),
        "sources_sha256": {name: sha(name) for name in sources},
        "what_a_survivor_is": "a candidate with zero counterexamples in the recorded trials on the recorded worlds; an empirical result, "
                              "not a proof",
        "not_ported": "the U(32) monad views named in the charter; the view family here is the group (Z/2)^3 of depth-slab exchanges",
        "core_defect_exposed_by_this_runner": "ll_unfold_to_anchor left boundary events in place when no frame had run since the anchor; "
                                              "corrected in native/liquidlight_core.c before the final certified benchmark run",
        "integration": {"target": "aquariuslab/computer, dwelling/growth/capsules/", "applied": False,
                        "not_run": cap["not_run"]},
        "capsule_check": cap,
        "exploration": ex,
        "pass": bool(ex["summary"]["pass"]) and same and cap["pass"],
    }
    out = os.path.join(ROOT, "receipts/PLATO-EXPLORATION-RECEIPT.json")
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(receipt, fh, indent=1)
        fh.write("\n")
    s = ex["summary"]
    print("wrote receipts/PLATO-EXPLORATION-RECEIPT.json: candidates=%d survivors=%d rejected=%d o0_o3_identical=%s capsule=%s pass=%s"
          % (s["candidates"], s["survivors"], s["rejected"], same, cap["pass"], receipt["pass"]))
    return 0 if receipt["pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
