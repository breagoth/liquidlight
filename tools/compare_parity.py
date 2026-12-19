#!/usr/bin/env python3
"""Compare the deterministic result vectors of several backend documents of the Glass-Shatter experiment.

Every result slot of the experiment step machine is an integer that does not depend on timing: observer counts,
query steps, audit mismatches, rewind checks, negative controls, and the SipHash digest chain over every frame
header (which binds the three additive seal sums). Two backends are bit-exact on the experiment when their
result vectors are equal for every (lattice, entity count) they both ran.

Usage: python3 -I tools/compare_parity.py reference.json other.json [other.json ...] [--out parity.json]
Exit status 0 when every compared vector is equal.
"""
import json
import sys


EXACT_CRITERIA = ("C1_max_steps_within_budget", "C2_isolation_audit_exact", "C6_still_sleep_ratio_above_0p95",
                  "C7_rewind_and_integrity", "C8_negative_controls_leave_zero")


def load(path):
    with open(path, encoding="utf-8") as fh:
        doc = json.load(fh)
    table = {}
    exact_ok = True
    for lat in doc["lattices"]:
        for name in EXACT_CRITERIA:
            if lat["criteria"].get(name) is not True:
                exact_ok = False
                print("%s: %dx%d criterion %s is not true" % (doc["backend"], lat["width"], lat["height"], name))
        for run in lat["runs"]:
            table[(lat["width"], lat["height"], run["entities"])] = run["results"]
    return doc["backend"], table, exact_ok


def main() -> int:
    args = [a for a in sys.argv[1:] if a != "--out"]
    out_path = None
    if "--out" in sys.argv:
        out_path = sys.argv[sys.argv.index("--out") + 1]
        args.remove(out_path)
    ref_name, ref, ref_ok = load(args[0])
    report = {"schema": "liquidlight.parity.v0", "reference": ref_name, "reference_exact_criteria_true": ref_ok,
              "exact_criteria": list(EXACT_CRITERIA), "comparisons": []}
    failed = 0 if ref_ok else 1
    for path in args[1:]:
        name, other, other_ok = load(path)
        if not other_ok:
            failed += 1
        common = sorted(set(ref) & set(other))
        slots = 0
        diffs = []
        for key in common:
            a, b = ref[key], other[key]
            for slot in sorted(set(a) | set(b)):
                slots += 1
                if a.get(slot) != b.get(slot):
                    diffs.append({"lattice": "%dx%d" % key[:2], "entities": key[2], "slot": slot,
                                  "reference": a.get(slot), "other": b.get(slot)})
        entry = {"backend": name, "exact_criteria_true": other_ok, "runs_compared": len(common), "slots_compared": slots,
                 "state_mismatch_slots": len(diffs), "equal": not diffs and bool(common),
                 "chains": {"%dx%d N=%d" % key: other[key]["chain_final"] for key in common}}
        if diffs:
            entry["first_mismatches"] = diffs[:12]
        report["comparisons"].append(entry)
        if diffs or not common:
            failed += 1
        print("%-36s vs %-36s runs=%d slots=%d state_mismatch_slots=%d %s" % (
            ref_name, name, len(common), slots, len(diffs), "EQUAL" if entry["equal"] else "DIFFERENT"))
    report["all_equal"] = failed == 0
    if out_path:
        with open(out_path, "w", encoding="utf-8") as fh:
            json.dump(report, fh, indent=1)
            fh.write("\n")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
