#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recompute all released tool offers and grade every historical sample offline."""
import hashlib
import json
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
spec = spec_from_file_location("comparison", HERE/"compare.py")
ranker = module_from_spec(spec)
spec.loader.exec_module(ranker)
check = ranker.check


def load(path):
    return json.loads(path.read_bytes())


def verify(cli):
    records = load(HERE/"outcomes.json")
    n = 0
    for cohort in records["series"]:
        folder = HERE/cohort["folder"]
        check(hashlib.sha256((folder/"SHA256SUMS").read_bytes()).hexdigest() == cohort["design"], "manifest")
        subprocess.run([sys.executable, "-IB", folder/cohort["validator"]], check=True)
        released = ranker.compare(cli, cli, folder)
        check(len(released) == len(cohort["cases"]), "inventory mismatch")
        n += len(released)
        for row, saved in zip(released,cohort["cases"]):
            check(row["id"] == saved["id"] and row["language"] == saved["language"]
                  and row["expected"] == saved["expected"], "input mismatch")
            check(row["legacy"]["offered"] == saved["legacy"], "legacy default changed")
            check(row["candidate"]["offered"] == saved["fourth"], "indexed result changed")
        for version in cohort["stages"]:
            historical = []
            for row in cohort["cases"]:
                expected = row["expected"]
                item = dict(id=row["id"], language=row["language"], expected=expected)
                for name in ("legacy","candidate"):
                    offered = row[version if name == "candidate" else name]
                    item[name] = dict(offered=offered, exact=offered==expected,
                                      missed=sorted(set(expected)-set(offered)),
                                      extra=sorted(set(offered)-set(expected)))
                historical.append(item)
            result = ranker.summarize(historical)
            check(result["candidate"] == cohort["counts"][version], "candidate totals")
            check(result["legacy"]["all"] == cohort["counts"]["legacy"]["all"], "legacy totals")
        print(folder.name, cohort["counts"]["legacy"]["all"]["exact"], "to",
              cohort["counts"]["fourth"]["all"]["exact"], "of", len(released))
    check(n == 258, "unexpected case count")
    print("Verified", n, "baseline and indexed projections, plus historical score totals.")


if __name__ == "__main__":
    verify(Path(sys.argv[1]))
