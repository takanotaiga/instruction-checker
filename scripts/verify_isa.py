"""Check emitted instructions in platform.cpp separately from runtime support."""
import platform
import re
import subprocess
import sys
from pathlib import Path

objects = [Path(p) for p in sys.argv[1:]]
if not objects:
    objects = list(Path("target/release/build").glob("ic*/**/*-platform.o"))
if not objects:
    sys.exit("Missing platform object file")
obj = max(objects, key=lambda p: p.stat().st_mtime_ns)
tool = ["otool", "-tvV"] if platform.system() == "Darwin" else ["objdump", "-d"]
disassembly = subprocess.check_output([*tool, str(obj)], text=True)
if platform.machine() in ("arm64", "aarch64"):
    required = "rev rbit clz dmb stlr ldar ldaddal crc32cw fadd uqadd smull fmla tbl ld2 ld3 ld4 st2 st3 st4 ldxr stxr ldaxr stlxr ldadd cas casp adds subs ands csel csinc csinv csneg adc sbc frinti frintx fcvtzs fcvtzu fcvtas"
else:
    required = "cpuid bswap popcnt blsi pdep pext crc32 pshufb pblendw vpaddusb vpgatherdd vpaddw vpmullq bextr tzcnt lzcnt movbe shlx shrx sarx lfence rdtsc rdtscp"
missing = []
for mnemonic in required.split():
    # Darwin appends element width and lane suffixes to some mnemonics.
    line = re.search(rf"[ \t]{mnemonic}(?:[qlw]|\.[0-9]+[a-z])?\b[^\n]*", disassembly)
    if not line:
        missing.append(mnemonic)
    else:
        print(line[0].strip())
if missing:
    sys.exit(f"Missing instructions in {obj}: {missing}")
