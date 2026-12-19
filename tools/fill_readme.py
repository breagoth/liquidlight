#!/usr/bin/env python3
"""Fill the status block of README.md from receipts/LIQUIDLIGHT-MASTER-RECEIPT.json.

Usage: python3 -I tools/fill_readme.py
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main() -> int:
    with open(os.path.join(ROOT, "receipts/LIQUIDLIGHT-MASTER-RECEIPT.json"), encoding="utf-8") as fh:
        m = json.load(fh)
    p1, p2, p3 = m["phase_1_core_primitive_and_glass_shatter"], m["phase_2_driver_and_adapters"], m["phase_3_plato_self_exploration"]
    cv = p1["core_verification"]
    slots = sum(c["slots"] for c in p1["parity"])
    differ = sum(c["slots_that_differ"] for c in p1["parity"])
    rows = [
        ("Core verification", "%d checks, %d failed; -O0 and -O3 transcripts byte-identical: %s" % (cv["checks"], cv["failed"], "yes" if cv["o0_o3_transcripts_byte_identical"] else "no")),
        ("Parity of the experiment", "-O3 against -O0, wasm32 and Metal 4: %s result slots compared, %d differ" % ("{:,}".format(slots), differ)),
        ("Exact criteria (steps, isolation audit, sleep ratio, rewind and integrity, negative controls)", "true on every backend and lattice" if not any(
            k in c["criteria_false"] for c in p1["criteria_false_cells"] for k in ("C1_max_steps_within_budget", "C2_isolation_audit_exact",
                                                                                 "C6_still_sleep_ratio_above_0p95", "C7_rewind_and_integrity",
                                                                                 "C8_negative_controls_leave_zero")) else "not all true; see the receipt"),
    ]
    for s in p1["stage2_summary"]:
        rows.append(("Stage 2 p50 per active observer, %s at %s" % (s["backend"], s["lattice"]),
                     "%s ns for %s entities; ratio %.3f, slope %+.4f" % (" / ".join("%.1f" % v for v in s["stage2_p50_ns"]),
                                                                          " / ".join("10^%d" % (len(str(e)) - 1) for e in s["entity_counts"]),
                                                                          s["p50_max_over_min"], s["p50_loglog_slope"])))
    for c in p1["criteria_false_cells"]:
        rows.append(("Criterion false", "%s on %s at %s" % (", ".join(k.split("_")[0] for k in c["criteria_false"]), c["backend"], c["lattice"])))
    for t in p1["charter_targets"]:
        if not t["met"]:
            rows.append(("Charter target not met", "%s. Measured: %s" % (t["target"], t["measured"])))
    rows.append(("Driver verification (recording host under node)", "%s" % p2["status"]))
    rows.append(("Exploration", p3["status"]))
    body = ["| Item | Result |", "|---|---|"] + ["| %s | %s |" % (a, b.replace("|", "/")) for a, b in rows]
    body += ["", "Phase 1 status as recorded: %s." % p1["status"]]
    path = os.path.join(ROOT, "README.md")
    text = open(path, encoding="utf-8").read()
    a, b = "<!-- README:STATUS:BEGIN -->", "<!-- README:STATUS:END -->"
    i, j = text.index(a), text.index(b)
    text = text[: i + len(a)] + "\n" + "\n".join(body) + "\n" + text[j:]
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    print("filled the README status block: %d rows" % len(rows))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
