"""Check one-to-one correspondence between the registry and the CI report."""
import csv
from collections import Counter, defaultdict
import gzip
from pathlib import Path
import base64
import sys
import textwrap

manifest, report = map(Path, sys.argv[1:])
names = manifest.read_text().splitlines()
with report.open(newline='') as stream:
    rows = list(csv.DictReader(stream))
if not names or len(names) != len(set(names)):
    sys.exit("Empty registry or duplicate case names")
if [r["case"] for r in rows] != names:
    sys.exit("CSV does not match the full registry")
groups = defaultdict(Counter)
for row in rows:
    name = row["case"]
    group = name.split(".")[0 if not name.startswith("std.") else 1]
    groups[group][row["status"]] += 1
    if name.startswith("simd.") or row["status"] not in ("PASS", "SKIP"):
        print(name, row["status"], row["detail"], file=sys.stderr)
print(f"{len(rows)} unique results verified",file=sys.stderr)
for group,c in sorted(groups.items()):
    if c["SKIP"]:
        print(f"SKIP {group} {c['SKIP']}",file=sys.stderr)
print(f'### {rows[0]["os"]} {rows[0]["arch"]} · {len(rows)} checks\n')
print('| Group | PASS | SKIP | Failed |\n|---|---:|---:|---:|')
for name, counts in sorted(groups.items()):
    failed = sum(counts.values()) - counts["PASS"] - counts["SKIP"]
    print(f'| {name} | {counts["PASS"]} | {counts["SKIP"]} | {failed} |')
# A job summary has a size limit. Preserve the entire CSV without external actions.
compressed = base64.b64encode(gzip.compress(report.read_bytes(), mtime=0)).decode()
print('\n<details><summary>Full CSV (Base64 + gzip)</summary>\n\n~~~text')
print(textwrap.fill(compressed, width=100, break_on_hyphens=False))
print('~~~\n\n</details>')
if any(r["status"] not in ("PASS", "SKIP") for r in rows):
    sys.exit("One or more cases failed")
