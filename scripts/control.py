"""Compare native runner findings to separate, minimal C++ programs."""
from pathlib import Path
import signal
import subprocess
import sys
import tempfile


def reproduce():
    # Keep the original verdicts in the CSV and the job summary. A known
    # discrepancy is only identified when the exact signature is reproduced.
    controls = {}
    with tempfile.TemporaryDirectory() as tmpdir:
        binary = Path(tmpdir) / "control"
        subprocess.run(["c++", "-std=c++20", "-O0", "scripts/library_control.cpp",
                        "-o", str(binary)], check=True)
        for kind in ("string", "wstring", "u8string", "u16string", "u32string",
                     "unordered_map", "unordered_set"):
            run = subprocess.run([str(binary), kind], capture_output=True, timeout=5)
            suffix = "insert.node_hint_conflict" if kind.startswith("unordered") else "compare.invalid_slice"
            case = f"std.container.{kind}.int.int.{suffix}" if kind == "unordered_map" else (
                f"std.container.{kind}.int.{suffix}" if kind == "unordered_set" else f"std.container.{kind}.{suffix}"
            )
            print(f"standalone {case}: exit {run.returncode}", file=sys.stderr)
            if run.returncode == 0:
                continue
            if suffix == "compare.invalid_slice" and run.returncode == -signal.SIGABRT and b"out_of_range" in run.stderr:
                controls[case] = "CRASH"
            elif suffix == "insert.node_hint_conflict" and run.returncode == 42:
                controls[case] = "FAIL"
            else:
                sys.exit(f"Unexpected standalone behavior for {case}: {run!r}")
    return controls
