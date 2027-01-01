"""Verify the case inventory and disassemble every generated vector operand."""
from collections import Counter
import csv
from pathlib import Path
import platform
import re
import subprocess
import sys

darwin = platform.system() == "Darwin"
arm = platform.machine() in {"arm64", "aarch64"}
arch = "arm64" if arm else "x86_64"

def load(suite):
    with open(f"ic-{suite}.csv", newline="") as f:
        rows = list(csv.DictReader(f))
    prefix = f"{suite}.{arch}."
    if not rows or any(not r["case"].startswith(prefix) for r in rows):
        sys.exit(f"Incorrect platform or empty {suite} registry")
    results = {r["case"][len(prefix):]: r["status"] for r in rows}
    if len(results) != len(rows) or set(results.values()) - {"PASS", "SKIP"}:
        sys.exit(f"Duplicate or failed {suite} cases")
    print(suite, len(rows), dict(Counter(results.values())))
    return results

for suite in ("simd", "fp"):
    results = load(suite)
    with open(f"catalogs/{suite}_{arch}.tsv") as f:
        catalog = {r["mnemonic"]: r["feature"] for r in csv.DictReader(f, delimiter="\t")}
    found = set()
    for name, status in results.items():
        fields = name.split(".")
        key = ".".join(fields[:2]) if fields[0] == "sve" else fields[0]
        if key not in catalog:
            sys.exit(f"Missing catalog entry: {name}")
        if catalog[key] == "base" and status != "PASS":
            sys.exit(f"Mandatory instruction not verified: {name}")
        found.add(key)
    if found != set(catalog):
        sys.exit(f"Unimplemented instructions: {sorted(set(catalog)-found)}")

cases = load("vreg")
objects = Path("target/release/build").glob("ic*/**/*-vreg_probes.o")
obj = max(objects, key=lambda p: p.stat().st_mtime_ns)
tool = ["otool", "-tvV"] if darwin else ["objdump", "-d"]
lines = subprocess.check_output(tool+[str(obj)], text=True).splitlines()
targets = {}
for i, line in enumerate(lines):
    m = re.search(r"\b_?ic_vec_(\w+)_target>?:$",line)
    if m:
        targets[m[1].replace("_", ".", 1)] = lines[i+1].strip().lower()
for case, status in cases.items():
    reg, role = case.split(".")
    if arm and reg.startswith(("z","p","ffr")):
        if darwin:
            if status != "SKIP":
                sys.exit(f"Expected no SVE assembly on Darwin: {case}")
            continue
    elif arm or reg.startswith(("mm","st")) or (reg.startswith("xmm") and role == "copy"):
        if status != "PASS":
            sys.exit(f"Baseline register case did not pass: {case}")
    text = targets.pop(case, "")
    if reg.startswith("st"):
        operand = rf"\bst\({reg[2:]}\)"
    elif reg == "ffr":
        operand = r"\bwrffr\b"
    else:
        operand = rf"\b{reg}\b"
    if not re.search(operand, text):
        sys.exit(f"Missing {case} operand: {text}")
if targets:
    sys.exit(f"Unregistered vector targets: {sorted(targets)}")
print(f"Verified {len(cases) - (49 if arm and darwin else 0)} fixed vector operands")
