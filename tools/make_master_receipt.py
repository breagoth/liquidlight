#!/usr/bin/env python3
"""Assemble receipts/LIQUIDLIGHT-MASTER-RECEIPT.json from the phase receipts and the verification transcripts.

Every value is read from a file in this workspace:
  receipts/LIQUIDLIGHT-M6-RECEIPT.json          Phase 1 benchmark
  receipts/LIQUIDLIGHT-ACCURACY.json            Phase 1 consolidation error study
  receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json      Phase 2 driver and adapter verification
  receipts/PLATO-EXPLORATION-RECEIPT.json       Phase 3 exploration
  build/test_o3.txt, build/test_o0.txt          core verification transcripts
  build/gates.json                              results of the closing checks (written by tools/closing_checks.sh)
The status of a phase is stated with its misses; a phase with a false criterion is not reported as a bare pass.

Usage: python3 -I tools/make_master_receipt.py
"""
import hashlib
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
        return json.load(fh)


def text(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
        return fh.read()


def sha(rel):
    h = hashlib.sha256()
    with open(os.path.join(ROOT, rel), "rb") as fh:
        for block in iter(lambda: fh.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


DELIVERABLES = [
    "spec/draft-lmtlssss-liquidlight-00.md", "spec/draft-lmtlssss-liquidlight-00.xml", "spec/ROLLOUT-MATRIX.md",
    "spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md",
    "native/liquidlight_core.h", "native/liquidlight_core.c", "native/liquidlight_query.h", "native/liquidlight_tables.h",
    "native/liquidlight_experiment.h", "native/liquidlight_experiment.c", "native/liquidlight_metal.mm", "Makefile",
    "wasm/liquidlight_core.wasm", "wasm/liquidlight_bench.wasm",
    "tests/test_core.c", "tests/bench_glass_shatter.c", "tests/bench_glass_shatter.h", "tests/bench_glass_shatter_wasm.mjs",
    "tests/verify_driver.mjs", "tests/accuracy_study.c", "tests/plato_liquidlight_explore.c",
    "driver/liquidlight-driver.mjs", "driver/adapters/shared.mjs", "driver/adapters/glass.mjs", "driver/adapters/water.mjs",
    "driver/adapters/beach.mjs", "driver/adapters/brot.mjs", "driver/adapters/fluid.mjs", "driver/adapters/denserender.mjs",
    "driver/adapters/jolt.mjs", "driver/adapters/site.mjs", "driver/adapters/aquariuslab-org.mjs",
    "driver/adapters/colony-technology.mjs", "driver/adapters/index.mjs",
    "plato/capsules/c95-liquidlight-slab-exchange.contract.json", "plato/capsules/c95-liquidlight-slab-exchange.kernel.c",
    "plato/capsules/c95-liquidlight-slab-exchange.harness.c",
    "receipts/LIQUIDLIGHT-M6-RECEIPT.json", "receipts/LIQUIDLIGHT-ACCURACY.json", "receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json",
    "receipts/PLATO-EXPLORATION-RECEIPT.json", "README.md", "driver/demo/index.html",
    "receipts/frames/glass-1170x2532-n10000-intact.png", "receipts/frames/glass-1170x2532-n10000-shatter.png",
]


def main() -> int:
    m6 = load("receipts/LIQUIDLIGHT-M6-RECEIPT.json")
    acc = load("receipts/LIQUIDLIGHT-ACCURACY.json")
    drv = load("receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json")
    pl = load("receipts/PLATO-EXPLORATION-RECEIPT.json")
    gates = load("build/gates.json")
    t3, t0 = text("build/test_o3.txt"), text("build/test_o0.txt")
    core = re.search(r"TEST_CORE checks=(\d+) failed=(\d+)", t3)

    primary = [s for s in m6["summary"] if s["backend"] != "cpu-c11-O0"]
    false_cells = [{"backend": s["backend"], "lattice": s["lattice"], "criteria_false": s["criteria_false"]} for s in m6["summary"] if s["criteria_false"]]
    exact = ("C1_max_steps_within_budget", "C2_isolation_audit_exact", "C6_still_sleep_ratio_above_0p95", "C7_rewind_and_integrity",
             "C8_negative_controls_leave_zero")
    exact_true = all(k in s["criteria_true"] for s in m6["summary"] for k in exact)
    parity_equal = all(c["equal"] for c in m6["parity"]["comparisons"])
    targets_missed = [t for t in m6["charter_targets"] if not t["met"]]
    phase1_clean = exact_true and parity_equal and not false_cells and not targets_missed
    if phase1_clean:
        p1 = "every criterion true and every charter target met"
    else:
        p1 = ("exact criteria C1, C2, C6, C7, C8 %s on every backend and lattice; parity %s; timing criteria false on %d of %d "
              "backend-lattice cells; %d charter target(s) not met"
              % ("true" if exact_true else "NOT all true", "equal on every slot" if parity_equal else "NOT equal", len(false_cells),
                 len(m6["summary"]), len(targets_missed)))

    ex = pl["exploration"]["summary"]
    x2r = gates["specification"]["xml2rfc_rendering"]
    ed = gates["hygiene"]["editorial"]
    not_done = [
        "no git push, no repository creation, no deploy",
        ("xml2rfc rendering was not run: %s" % x2r) if isinstance(x2r, str) else
        ("the RFCXML was rendered with %s from a %s: exit status %d, %d errors, %d warnings (%d about line or table width); the "
         "rendering was not reviewed page by page and the width warnings were not all removed"
         % (x2r["tool"], x2r["where"], x2r["exit_status"], x2r["errors"], x2r["warnings"], x2r["warnings_about_line_or_table_width"])),
        "the editorial pre-publication gate did not clear: %s (%d documents, %d of %d sentences flagged by its lint)"
        % (ed["status"], ed["documents"], ed["flagged_sentences"], ed["sentences"]),
        "no browser and no physical display took part in the driver verification of this workspace",
        "no adapter was applied to its target repository; site integration points are unverified against site source",
        "the growth pipeline of aquariuslab/computer was not run; the worked capsule passed the local contract check only",
        "the U(32) monad views named in the charter were not ported; Phase 3 studies the group (Z/2)^3 of depth-slab exchanges",
    ]
    receipt = {
        "schema": "liquidlight.master.receipt.v0",
        "provenance_tag": "measured",
        "workspace": "liquidlight revision 00",
        "host": m6["backends"]["cpu-c11-O3"]["host_at_start"],
        "phase_1_core_primitive_and_glass_shatter": {
            "status": p1,
            "clean_pass": phase1_clean,
            "certified_run": {"name": m6["run"]["name"], "started_utc": m6["run"]["started_utc"], "finished_utc": m6["run"]["finished_utc"],
                              "exit_status": m6["run"]["exit_status"]},
            "criteria_false_cells": false_cells,
            "charter_targets": m6["charter_targets"],
            "c3_across_runs": m6["c3_across_runs"],
            "parity": [{"backend": c["backend"], "runs": c["runs_compared"], "slots": c["slots_compared"], "slots_that_differ": c["state_mismatch_slots"]}
                       for c in m6["parity"]["comparisons"]],
            "metal_cross_audit": {k: m6["metal_cross_audit"][k] for k in ("api_path", "dispatches", "audited_frames", "frames_with_different_verdict")},
            "stage2_summary": [{k: s[k] for k in ("backend", "lattice", "entity_counts", "stage2_p50_ns", "stage2_p95_ns", "stage2_p99_ns",
                                                  "p50_max_over_min", "p50_loglog_slope")} for s in primary],
            "core_verification": {"checks": int(core.group(1)), "failed": int(core.group(2)), "o0_o3_transcripts_byte_identical": t3 == t0},
            "hash_vectors": gates["vectors"],
            "wasm": gates["wasm"],
            "specification": gates["specification"],
            "clean_build": gates.get("clean_build", "not run"),
            "consolidation_error": [{"entities": r["entities"],
                                     "debris_per_pixel_mean_abs": r["after_16_shatter_frames"]["mean_abs_err"],
                                     "debris_per_pixel_mean_signed": r["after_16_shatter_frames"]["mean_signed_err"],
                                     "debris_cell_mean_abs": r["after_16_shatter_frames_cell_means"]["mean_abs_err_of_cell_mean"],
                                     "debris_cell_mean_signed": r["after_16_shatter_frames_cell_means"]["mean_signed_err_of_cell_mean"]}
                                    for r in acc["runs"]],
            "receipt": "receipts/LIQUIDLIGHT-M6-RECEIPT.json",
        },
        "phase_2_driver_and_adapters": {
            "status": "driver verification: %d checks, %d failed; adapters executed here against the real core; no target repository "
                      "was changed, built or deployed" % (drv["checks"], drv["failed"]),
            "clean_pass": drv["failed"] == 0,
            "verification_host": "a recording host under %s; no browser and no physical display" % drv["node"],
            "adapters": drv["measured"]["adapters"],
            "measured": {k: v for k, v in drv["measured"].items() if k != "adapters"},
            "rollout_matrix": "spec/ROLLOUT-MATRIX.md",
            "receipt": "receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json",
        },
        "phase_3_plato_self_exploration": {
            "status": "%d candidates, %d survivors, %d rejected; planted false claims rejected %s; planted true claims survived %s; "
                      "-O0 and -O3 outputs byte-identical: %s; survivors are empirical, not proofs"
                      % (ex["candidates"], ex["survivors"], ex["rejected"], ex["planted_false_rejected"], ex["planted_true_survived"],
                         "true" if pl["o0_o3_byte_identical"] else "false"),
            "clean_pass": bool(pl["pass"]),
            "cavities": pl["exploration"]["cavities"],
            "survivor_seal_sha256": pl["exploration"]["survivor_seal_sha256"],
            "not_ported": pl["not_ported"],
            "capsule": {"id": pl["capsule_check"]["capsule"], "contract_errors": len(pl["capsule_check"]["contract_errors"]),
                        "measured_line": pl["capsule_check"]["measured_line"], "applied_to_aquariuslab_computer": False},
            "document": "spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md",
            "receipt": "receipts/PLATO-EXPLORATION-RECEIPT.json",
            "ran_with_phase_1_criteria_unmet": not phase1_clean,
            "gate_decision": ("Phase 3 ran although Phase 1 has unmet items (see criteria_false_cells and charter_targets). The exact "
                              "criteria and the parity are true; the unmet items are timing figures. This was the session's decision, "
                              "on reviewer guidance, and it is recorded here for owner review.") if not phase1_clean else
                             "Phase 1 and Phase 2 were clean when Phase 3 ran.",
        },
        "hygiene": gates["hygiene"],
        "corrections_made_during_the_work": gates["corrections"],
        "peer_input": gates["peer_input"],
        "not_done": not_done,
        "deliverables_sha256": {name: sha(name) for name in DELIVERABLES},
    }
    with open(os.path.join(ROOT, "receipts/LIQUIDLIGHT-MASTER-RECEIPT.json"), "w", encoding="utf-8") as fh:
        json.dump(receipt, fh, indent=1)
        fh.write("\n")
    print("wrote receipts/LIQUIDLIGHT-MASTER-RECEIPT.json")
    print("  phase 1: %s" % p1)
    print("  phase 2: %s" % receipt["phase_2_driver_and_adapters"]["status"])
    print("  phase 3: %s" % receipt["phase_3_plato_self_exploration"]["status"])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
