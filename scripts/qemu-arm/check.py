"""Supplement native CI by comparing Arm instruction fixtures under TCG."""
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

here = Path(__file__).resolve().parent
cpp = here.parents[1] / "cpp"
qemu = os.environ.get("QEMU", "qemu-system-aarch64")
fixed = re.findall(r"ARM_INSN\((0x\w+)\)", (cpp / "vector_arm/generated.inc").read_text())
sve = dict(re.findall(r'SVE_TEST\((\w+),.*?"([^"]+)"\)', (cpp / "vector_sve/generated.inc").read_text()))
sve2 = dict(re.findall(r"IC_DEFINE\(\d+, (0x\w+)\) // (\w+)", (cpp / "vector_arm/sve2.inc").read_text()))
sve2 = {op: code for code, op in sve2.items()}
special = dict(re.findall(r"\b(?:CASE|TEST|RAW)\((\w+),[^()]+?,\s*(0x[\da-f]+)\)",
                          (cpp / "vector_svefp.cpp").read_text() + (cpp / "vector_svemem.cpp").read_text()))


extras = dict(re.findall(r"ROW\((\w+), [^,]+, [^,]+, (0x[0-9a-f]+),",
                         (cpp / "vector_sveextra.cpp").read_text()))


def sequence(kind, name, index):
    """X8 points at the mutable fixture, also the start of the comparison."""
    op = name.split(".")[3]
    if kind == "fixed":
        return f"""
        ldr x14,[x8,#136]
        msr nzcv,x14
        ldp q0,q1,[x8]
        ldp q2,q3,[x8,#32]
        ldr x9,[x8,#128]
        add x10,x8,#64
        .inst {fixed[index]}
        stp q0,q1,[x8]
        stp q2,q3,[x8,#32]
        str x9,[x8,#128]
        mrs x14,nzcv
        str x14,[x8,#136]
        mrs x14,fpsr
        str x14,[x8,#144]"""
    if kind == "sve":
        body = sve[op].replace("\\n", "\n")
        return f"mov x9,x8\nrdffr p7.b\n{body}wrffr p7.b"
    if kind == "sve2":
        return f"""
        ldp x0,x1,[x8]
        ldr x2,[x8,#16]
        ptrue p0.b
        dup z0.d,x0
        dup z1.d,x1
        dup z2.d,x2
        .inst {sve2[op]}
        st1b {{z0.b}},p0,[x8]"""
    offset = 256 if kind == "fp" else 1024
    setup = f"mov x9,x8\nadd x10,x9,#{offset}\nadd x11,x10,#{offset}\n"
    if kind == "fp":
        return setup + f"""
        ptrue p0.b
        ldr z0,[x9]
        ldr z1,[x10]
        ldr z2,[x11]
        ldr z3,[x11]
        .inst {special[op]}
        str z0,[x9]"""
    if kind == "extra":
        setup = ".inst 0x25207810" if op == "pext" else ""
        return f"""
        add x11,x8,#1024
        mov x12,xzr
        ldr z0,[x8]
        ldr z1,[x8,#1,mul vl]
        ldr z2,[x8,#2,mul vl]
        ldr z3,[x8,#3,mul vl]
        ptrue p0.b
        .inst 0x2518e402
        {setup}
        .inst {extras[op]}
        str z0,[x8]
        str p2,[x11]
        str x12,[x8,#1056]"""
    if kind != "memory":
        raise ValueError(kind)
    predicate = "pfalse p0.b" if name.endswith("none_active") else "ptrue p0.b"
    return setup + f"""
        rdffr p1.b
        setffr
        {predicate}
        ldr z0,[x10]
        ldr z1,[x10,#1,mul vl]
        ldr z2,[x10,#2,mul vl]
        ldr z3,[x10,#3,mul vl]
        ldr z4,[x11]
        .inst {special[op]}
        str z0,[x10]
        str z1,[x10,#1,mul vl]
        str z2,[x10,#2,mul vl]
        str z3,[x10,#3,mul vl]
        wrffr p1.b"""


def build(tmp, vl):
    rows = subprocess.check_output([tmp / "fixtures", str(vl)], text=True).splitlines()
    asm = [(here / "start.s").read_text().replace("VL_BYTES", str(vl or 16))]
    payload = bytearray()
    for row in rows:
        kind, name, index, initial, reference = row.split()
        inputs, expected = bytes.fromhex(initial), bytes.fromhex(reference)
        offset = len(payload)
        payload.extend(inputs + expected)
        asm.append(f"""
        adr x8,1f
        mov x28,#0
        msr fpcr,xzr
        msr fpsr,xzr
        {sequence(kind, name, int(index))}
        cbnz x28,3f
        add x7,x8,#{len(inputs)}
        mov x6,#{len(expected)}
        bl compare
        cbz x0,7f
        adr x1,4f
        b 5f
    3:  adr x1,6f
    5:  mov x0,#4
        hlt #0xf000
        b 7f
    4:  .asciz "FAIL {name}\\n"
    6:  .asciz "SKIP {name}\\n"
        .balign {4096 if kind == "memory" else 64}
    1:  .incbin "data.bin",{offset},{len(inputs)+len(expected)}
        .balign 4
    7:
        """)
    asm.append("b finish\n")
    (tmp / "data.bin").write_bytes(payload)
    subprocess.run(["clang", "-target", "aarch64-linux-gnu", "-march=armv9-a+sve2",
                    "-x", "assembler", "-c", "-o", "image.o", "-"],
                   cwd=tmp, input="\n".join(asm), text=True, check=True)
    # No linker needed: the program has only section-relative references.
    elf = (tmp / "image.o").read_bytes()
    if elf[:6] != b"\x7fELF\x02\x01":
        raise ValueError("expected 64-bit little-endian ELF")
    off = struct.unpack_from("<Q", elf, 40)[0]
    sections = [struct.unpack_from("<IIQQQQIIQQ", elf, off + 64 * i)
                for i in range(struct.unpack_from("<H", elf, 60)[0])]
    if any(s[1] in (4, 9) for s in sections):
        raise ValueError("unresolved relocation")
    code, = [s for s in sections if s[1] == 1 and s[2] & 4]
    (tmp / "image.bin").write_bytes(elf[code[4]:code[4] + code[5]])
    return len(rows)


with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    subprocess.run(["clang++", "-std=c++20", "-I", cpp, here / "fixtures.cpp",
                    "-o", tmp / "fixtures"], check=True)
    failed = 0
    for vl in (0, 16, 32, 64, 256):
        total = build(tmp, vl)
        result = subprocess.run([qemu, "-machine", "virt", "-accel", "tcg", "-cpu",
                                 f"max,sve-max-vq={max(1, vl // 16)}", "-nographic",
                                 "-nodefaults", "-semihosting", "-kernel", "image.bin"],
                                cwd=tmp, timeout=30, text=True, capture_output=True)
        log = result.stdout + result.stderr
        print(log.removesuffix("COMPLETE\n"), end="")
        if result.returncode or "COMPLETE\n" not in log:
            raise SystemExit("guest did not complete")
        bad, skip = log.count("FAIL "), log.count("SKIP ")
        label = f"SVE VL={vl * 8}" if vl else "AdvSIMD + FP"
        print(f"{label} | {total - bad - skip} pass | {bad} fail | {skip} skip")
        failed += bad + int(bad + skip >= total)
    raise SystemExit(int(failed != 0))
