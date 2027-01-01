"""Exercise the TSC fallback in a child with exactly one permitted CPU."""
import csv
import os
from pathlib import Path
import subprocess
import tempfile

cpu = min(os.sched_getaffinity(0))
with tempfile.TemporaryDirectory() as d:
    path = Path(d) / "tsc.csv"
    subprocess.run([
        "taskset", "-c", str(cpu), "./target/release/ic", "check", "cpp",
        "--filter", "cpu.x86.tsc.", "--jobs", "4", "--show", f"--csv={path}",
    ], check=True)
    with path.open(newline="") as f:
        rows = {r["case"]: r for r in csv.DictReader(f)}
    if rows["cpu.x86.tsc.cpuid"]["status"] != "PASS":
        raise SystemExit("CPUID should be independent of affinity")
    for op in ("rdtsc", "rdtscp"):
        row = rows[f"cpu.x86.tsc.{op}.migrate"]
        if row["status"] != "SKIP":
            raise SystemExit(f"{op} unexpectedly attempted migration on one CPU")
