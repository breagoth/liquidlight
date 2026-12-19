#!/usr/bin/env python3
"""Fill the generated blocks of spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md from the exploration receipt.

  PLATO:RESULTS   summary by family and the table of survivors
  PLATO:CONTROLS  planted claims, checker controls, cavity counts
  PLATO:CAPSULE   the local contract check of the worked capsule

Sources: receipts/PLATO-EXPLORATION-RECEIPT.json and the capsule check inside it.
Usage: python3 -I tools/fill_plato.py
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOC = os.path.join(ROOT, "spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md")
FAMILY = {"daat": "Da'at equilibrium (4.1)", "views": "depth-slab exchange views (4.2)", "horizon": "horizon laws (4.3)",
          "lanes": "conserved lane sums (4.4)", "commute": "commutation (4.5)"}


def block(text, name, body):
    a, b = "<!-- PLATO:%s:BEGIN -->" % name, "<!-- PLATO:%s:END -->" % name
    i, j = text.index(a), text.index(b)
    return text[: i + len(a)] + "\n" + body.rstrip() + "\n" + text[j:]


def main() -> int:
    with open(os.path.join(ROOT, "receipts/PLATO-EXPLORATION-RECEIPT.json"), encoding="utf-8") as fh:
        rc = json.load(fh)
    ex = rc["exploration"]
    cands = ex["candidates"]
    s = ex["summary"]
    L = ["One run, seed %s. %d candidates, %d survivors, %d rejected, %d vacuous. The -O0 and -O3 builds produced "
         "byte-identical transcripts and receipts (%s)." % (ex["seed"], s["candidates"], s["survivors"], s["rejected"], s["vacuous"],
                                                          "true" if rc["o0_o3_byte_identical"] else "false"), "",
         "| Family | Candidates | Survivors | Rejected | Trials |", "|---|---|---|---|---|"]
    for fam, name in FAMILY.items():
        rows = [c for c in cands if c["family"] == fam]
        L.append("| %s | %d | %d | %d | %d |" % (name, len(rows), sum(c["verdict"] == "survivor" for c in rows),
                                                  sum(c["verdict"] == "rejected" for c in rows), sum(c["trials"] for c in rows)))
    L += ["", "Survivors:", "", "| Candidate | Claim | Held in trials |", "|---|---|---|"]
    for c in cands:
        if c["verdict"] == "survivor":
            L.append("| `%s` | %s%s | %d of %d |" % (c["id"], c["claim"], " (planted true claim)" if c["planted"] == "true claim" else "", c["held"], c["trials"]))
    L += ["", "Rejected candidates are listed in the receipt with their first counterexample. Three examples:", ""]
    shown = 0
    for wanted in ("daat.control.sleep.now.suffices", "views.slab.xor7.emitter", "horizon.period.p7"):
        for c in cands:
            if c["id"] == wanted and c["verdict"] == "rejected":
                L.append("- `%s`: %s." % (c["id"], c["first_counterexample"]))
                shown += 1
    text = open(DOC, encoding="utf-8").read()
    text = block(text, "RESULTS", "\n".join(L))

    cv = ex["cavities"]
    C = ["| Control | Result |", "|---|---|",
         "| planted false claims rejected | %s |" % s["planted_false_rejected"],
         "| planted true claims that survived | %s |" % s["planted_true_survived"]]
    for k in ex["checker_controls"]:
        C.append("| %s | reported %d, %s |" % (k["control"], k["reported"], "pass" if k["pass"] else "fail"))
    C += ["| cavities entered by trials | %d |" % cv["entered"], "| cavities exact after the unfold | %d |" % cv["exact_after_unfold"],
          "| cavities with state_mismatch after the unfold | %d |" % cv["state_mismatch"],
          "| seal audit failures, parity errors after an unfold | %d, %d |" % (cv["seal_audit_failures"], cv["parity_errors"]),
          "| frames run, audits run | %d, %d |" % (cv["frames"], cv["audits"]),
          "| state_mismatch observers and Layer 2 mismatches found by audits inside trials | %d |" % cv["audit_and_layer2_mismatch_total_inside_trials"],
          "", "Survivor seal (SHA-256 chain over the survivors in order): `%s`." % ex["survivor_seal_sha256"]]
    text = block(text, "CONTROLS", "\n".join(C))

    cap = rc["capsule_check"]
    K = ["Local check (`node tools/check_capsule.mjs plato/capsules/%s`): %d contract errors; kernel %d bytes, harness %d bytes; "
         "harness time %.3f s. Measured line:" % (cap["capsule"], len(cap["contract_errors"]), cap["kernel_bytes"], cap["harness_bytes"], cap["harness_seconds"]),
         "", "```", cap["measured_line"], "```"]
    text = block(text, "CAPSULE", "\n".join(K))
    with open(DOC, "w", encoding="utf-8") as fh:
        fh.write(text)
    print("filled the plato document: %d survivors listed, %d example rejects" % (s["survivors"], shown))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
