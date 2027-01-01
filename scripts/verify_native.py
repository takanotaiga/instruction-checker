"""Check each register test target in the linked executable, not its setup."""
import csv
import platform
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

darwin = platform.system() == "Darwin"
arm = platform.machine() in {"arm64", "aarch64"}
binary = Path("target/release/ic")
command = ["otool", "-tvV"] if darwin else ["objdump", "-d"]
# Disassemble the generated object. Each target label immediately precedes
# exactly one tested instruction, independently from the register save code.
obj = max(Path("target/release/build").glob("ic*/**/*reg_probes.o"),
          key=lambda p: p.stat().st_mtime_ns)
lines = subprocess.check_output(command + [str(obj)], text=True).splitlines()
targets = {}
for num, line in enumerate(lines):
    match = re.search(r'\b_?ic_reg_(\w+)_target>?:$', line)
    if match:
        targets[match[1]] = lines[num + 1].strip()
with open("ic-reg.csv", newline="") as stream:
    expected = {row["case"].split(".", 2)[2].replace(".", "_") for row in csv.DictReader(stream)}
if not expected or targets.keys() != expected:
    sys.exit(f"Unexpected register probes: {targets.keys() ^ expected}")
for key, text in targets.items():
    reg, role = key.split("_")
    if not re.search(rf"\b{reg}\b", text):
        sys.exit(f"Wrong operand for {key}: {text}")
    if not re.search(r"\b(mov|orr|add|mvn|orn|not|lea)[lbqw]?\b", text):
        sys.exit(f"Unexpected instruction for {key}: {text}")
print(f"Verified instruction and named operand for {len(expected)} probes")

for suite in ["isa", "reg"]:
    with open(f"ic-{suite}.csv", newline="") as stream:
        results = list(csv.DictReader(stream))
    print(suite, len(results), dict(Counter(r["status"] for r in results)))
    if not results or any(r["status"] not in ("PASS","SKIP") for r in results):
        sys.exit(f"{suite} failed")
    if suite == "reg" and any(r["status"] != "PASS" for r in results):
        sys.exit("A registered GPR did not pass")
    if suite == "isa":
        with open(f"catalogs/{'arm64' if arm else 'x86_64'}.tsv") as stream:
            base = [r["mnemonic"] for r in csv.DictReader(stream, delimiter="\t") if r["feature"]=="base"]
        for row in results:
            tail=row["case"].split(".",2)[2]
            key=tail.split(".")[0]
            if tail.startswith(("b.cond.","bc.cond.")):
                key+=".cond"
            if key in base and row["status"] != "PASS":
                sys.exit(f"Base case did not pass: {row}")
