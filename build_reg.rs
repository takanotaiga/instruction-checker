// Generate leaf functions with fixed operands. The target instruction has
// its own symbol so the verifier never counts a prologue instruction.
use std::{env, fmt::Write, fs, path::PathBuf};
const X86: [[&str; 4]; 16] = [
    ["rax", "eax", "ax", "al"],
    ["rcx", "ecx", "cx", "cl"],
    ["rdx", "edx", "dx", "dl"],
    ["rbx", "ebx", "bx", "bl"],
    ["rsp", "esp", "sp", "spl"],
    ["rbp", "ebp", "bp", "bpl"],
    ["rsi", "esi", "si", "sil"],
    ["rdi", "edi", "di", "dil"],
    ["r8", "r8d", "r8w", "r8b"],
    ["r9", "r9d", "r9w", "r9b"],
    ["r10", "r10d", "r10w", "r10b"],
    ["r11", "r11d", "r11w", "r11b"],
    ["r12", "r12d", "r12w", "r12b"],
    ["r13", "r13d", "r13w", "r13b"],
    ["r14", "r14d", "r14w", "r14b"],
    ["r15", "r15d", "r15w", "r15b"],
];
struct Generator {
    asm: String,
    decl: String,
    rows: String,
    arm: bool,
    apple: bool,
}
impl Generator {
    fn emit(
        &mut self,
        reg: &str,
        role: &str,
        (src, dst): (usize, usize),
        width: usize,
        op: &str,
        insn: &str,
    ) {
        let id = format!("ic_reg_{reg}_{role}");
        let sym = if self.apple {
            format!("_{id}")
        } else {
            id.clone()
        };
        let arch = if self.arm { "arm64" } else { "x86_64" };
        writeln!(self.decl, "extern \"C\" void {id}(State*);").unwrap();
        writeln!(
            self.rows,
            "{{\"reg.{arch}.{reg}.{role}\",{id},{src},{dst},{width},Op::{op}}},"
        )
        .unwrap();
        let a = &mut self.asm;
        writeln!(a, ".p2align 4\n.globl {sym}\n{sym}:").unwrap();
        if self.arm {
            // 0..247 caller bank, 256..511 captured bank, 512 NZCV, 544/560 frame records.
            let valid = |i: usize| i != 18 || !self.apple;
            let adjust = if dst == 31 && op == "Adjust" { 16 } else { 0 };
            writeln!(a, "sub sp, sp, #640").unwrap();
            for i in (0..31).filter(|&i| valid(i)) {
                writeln!(a, "str x{i}, [sp, #{}]", 8 * i).unwrap();
            }
            // Keep the output pointer above the highest temporary SP. A Linux
            // signal frame below SP may overwrite the bottom two saved slots.
            writeln!(a, "str x0,[sp,#536]\nmov x1, sp\nstr x1, [x0, #248]").unwrap();
            if self.apple {
                writeln!(a,"add x1, sp, #544\nstp x29, x30, [x1]\nstp x29, x30, [x1,#16]\nmov x29,x1\nstr x29,[x0,#232]").unwrap();
            }
            // Set a known pattern of NZCV bits, then perform only flag-preserving operations.
            writeln!(a, "mov x1, #0xa0000000\nmsr nzcv, x1").unwrap();
            for i in (0..31)
                .rev()
                .filter(|&i| valid(i) && !(self.apple && i == 29))
            {
                writeln!(a, "ldr x{i}, [x0,#{}]", 8 * i).unwrap();
            }
            writeln!(a, ".globl {sym}_target\n{sym}_target:\n{insn}").unwrap();
            for i in (0..31).filter(|&i| valid(i)) {
                writeln!(a, "str x{i}, [sp,#{}]", 256 + 8 * i - adjust).unwrap();
            }
            writeln!(
                a,
                "mov x1,sp\nstr x1,[sp,#{}]\nmrs x1,nzcv\nstr x1,[sp,#{}]",
                504 - adjust,
                512 - adjust
            )
            .unwrap();
            if adjust != 0 {
                writeln!(a, "sub sp,sp,#16").unwrap();
            }
            writeln!(a, "ldr x0,[sp,#536]").unwrap();
            for i in (0..33).filter(|&i| valid(i)) {
                writeln!(
                    a,
                    "ldr x1,[sp,#{}]\nstr x1,[x0,#{}]",
                    256 + i * 8,
                    264 + i * 8
                )
                .unwrap();
            }
            for i in (19..=30).rev() {
                writeln!(a, "ldr x{i},[sp,#{}]", i * 8).unwrap();
            }
            writeln!(a, "add sp,sp,#640\nret").unwrap();
        } else {
            let adjust = if dst == 4 && op == "Adjust" { 16 } else { 0 };
            writeln!(a, "subq $568,%rsp").unwrap();
            for (i, r) in X86.iter().enumerate() {
                writeln!(a, "movq %{},{}(%rsp)", r[0], 8 * i).unwrap();
            }
            writeln!(a, "movq %rsp,32(%rdi)").unwrap();
            for (i, r) in X86
                .iter()
                .enumerate()
                .rev()
                .filter(|(i, _)| *i != 4 && *i != 7)
            {
                writeln!(a, "movq {}(%rdi),%{}", 8 * i, r[0]).unwrap();
            }
            writeln!(a,"movq 56(%rdi),%rdi\nstc\npushfq\npopq 528(%rsp)\n.globl {sym}_target\n{sym}_target:\n{insn}").unwrap();
            for (i, r) in X86.iter().enumerate() {
                writeln!(a, "movq %{},{}(%rsp)", r[0], 256 + 8 * i - adjust).unwrap();
            }
            if adjust != 0 {
                writeln!(a, "leaq -16(%rsp),%rsp").unwrap();
            }
            writeln!(a,"pushfq\npopq 512(%rsp)\nmovq 56(%rsp),%rdi\nmovq 528(%rsp),%rax\nmovq %rax,256(%rdi)").unwrap();
            for i in (0..16).chain([32]) {
                writeln!(
                    a,
                    "movq {}(%rsp),%rax\nmovq %rax,{}(%rdi)",
                    256 + 8 * i,
                    264 + 8 * i
                )
                .unwrap();
            }
            for i in [3, 5, 12, 13, 14, 15] {
                writeln!(a, "movq {}(%rsp),%{}", 8 * i, X86[i][0]).unwrap();
            }
            writeln!(a, "addq $568,%rsp\nret").unwrap();
        }
    }
    fn arm_cases(&mut self) {
        for i in 0..31 {
            if self.apple && i == 18 {
                continue;
            }
            for (prefix, bits) in [("x", 64), ("w", 32)] {
                let r = format!("{prefix}{i}");
                let j = if i == 0 { 1 } else { 0 };
                self.emit(
                    &r,
                    "read",
                    (i, j),
                    bits,
                    "Copy",
                    &format!("mov {prefix}{j},{r}"),
                );
                if self.apple && i == 29 {
                    if bits == 64 {
                        self.emit(&r, "adjust", (i, i), bits, "Adjust", "add x29,x29,#16");
                    }
                    continue;
                }
                self.emit(
                    &r,
                    "write",
                    (j, i),
                    bits,
                    "Copy",
                    &format!("mov {r},{prefix}{j}"),
                );
                self.emit(&r, "alias", (i, i), bits, "Invert", &format!("mvn {r},{r}"));
            }
        }
        for (prefix, bits) in [("x", 64), ("w", 32)] {
            let z = format!("{prefix}zr");
            self.emit(
                &z,
                "read",
                (32, 0),
                bits,
                "Zero",
                &format!("mov {prefix}0,{z}"),
            );
            self.emit(
                &z,
                "discard",
                (0, 32),
                bits,
                "Discard",
                &format!("mov {z},{prefix}0"),
            );
        }
        self.emit("sp", "read", (31, 0), 64, "Copy", "mov x0,sp");
        self.emit("wsp", "read", (31, 0), 32, "Copy", "mov w0,wsp");
        self.emit("sp", "adjust", (31, 31), 64, "Adjust", "add sp,sp,#16");
    }
    fn x86_cases(&mut self) {
        for (i, names) in X86.iter().enumerate() {
            for (k, (bits, suffix)) in [(64, "q"), (32, "l"), (16, "w"), (8, "b")]
                .iter()
                .enumerate()
            {
                let r = names[k];
                let j = if i == 0 { 1 } else { 0 };
                let other = X86[j][k];
                self.emit(
                    r,
                    "read",
                    (i, j),
                    *bits,
                    "Copy",
                    &format!("mov{suffix} %{r},%{other}"),
                );
                if i == 4 {
                    if *bits == 64 {
                        self.emit(r, "adjust", (i, i), 64, "Adjust", "leaq 16(%rsp),%rsp");
                    }
                    if *bits < 32 {
                        self.emit(
                            r,
                            "alias",
                            (i, i),
                            *bits,
                            "Copy",
                            &format!("mov{suffix} %{r},%{r}"),
                        );
                    }
                    continue;
                }
                self.emit(
                    r,
                    "write",
                    (j, i),
                    *bits,
                    "Copy",
                    &format!("mov{suffix} %{other},%{r}"),
                );
                self.emit(
                    r,
                    "alias",
                    (i, i),
                    *bits,
                    "Invert",
                    &format!("not{suffix} %{r}"),
                );
            }
        }
        for (i, r) in ["ah", "ch", "dh", "bh"].iter().enumerate() {
            let j = if i == 0 { 1 } else { 0 };
            let other = X86[j][3];
            self.emit(
                r,
                "read",
                (i, j),
                8,
                "ReadHigh",
                &format!("movb %{r},%{other}"),
            );
            self.emit(
                r,
                "write",
                (j, i),
                8,
                "WriteHigh",
                &format!("movb %{other},%{r}"),
            );
            self.emit(r, "alias", (i, i), 8, "InvertHigh", &format!("notb %{r}"));
        }
    }
}
pub fn configure(build: &mut cc::Build) -> PathBuf {
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    let mut g = Generator {
        asm: ".text\n".into(),
        decl: String::new(),
        rows: String::new(),
        arm: env::var("CARGO_CFG_TARGET_ARCH").unwrap() == "aarch64",
        apple: env::var("CARGO_CFG_TARGET_OS").unwrap() == "macos",
    };
    if g.arm {
        g.arm_cases();
    } else {
        g.x86_cases();
    }
    if !g.apple {
        g.asm.push_str(".section .note.GNU-stack,\"\",%progbits\n");
    }
    let file = out.join("reg_probes.S");
    fs::write(&file, g.asm).unwrap();
    fs::write(out.join("reg_decl.inc"), g.decl).unwrap();
    fs::write(out.join("reg_cases.inc"), g.rows).unwrap();

    build.include(out);
    file
}
