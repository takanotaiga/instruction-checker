// Each generated function receives a bank of lane-specific bytes, executes
// one fixed-register instruction, then snapshots the bank before returning.
use std::{env, fmt::Write, fs, path::PathBuf};
struct Gen {
    asm: String,
    decl: String,
    rows: String,
    apple: bool,
    arm: bool,
}
impl Gen {
    fn row(&mut self, reg: &str, role: &str, gate: &str, layout: &str, idx: usize, insn: &str) {
        let arch = if self.arm { "arm64" } else { "x86_64" };
        let id = format!("ic_vec_{reg}_{role}");
        let sym = if self.apple {
            format!("_{id}")
        } else {
            id.clone()
        };
        let absent = self.apple && gate == "Sve";
        let store = role == "store";
        let func = if absent { "nullptr" } else { &id };
        writeln!(
            self.rows,
            "{{\"vreg.{arch}.{reg}.{role}\",Gate::{gate},Bank::{layout},{idx},{store},{func}}},"
        )
        .unwrap();
        if absent {
            return;
        }
        writeln!(
            self.decl,
            "extern \"C\" void {id}(const unsigned char*,unsigned char*);"
        )
        .unwrap();
        let a = &mut self.asm;
        writeln!(a, ".p2align 4\n.globl {sym}\n{sym}:").unwrap();
        let target = format!(".globl {sym}_target\n{sym}_target:\n{insn}");
        if self.arm {
            writeln!(a, "sub sp,sp,#128").unwrap();
            for n in 8..16 {
                writeln!(a, "str q{n},[sp,#{}]", (n - 8) * 16).unwrap();
            }
            if gate == "Sve" {
                // Linux SVE: Z register stride = VL, predicate stride = VL / 8.
                if layout == "Ffr" {
                    writeln!(
                        a,
                        "rdffr p1.b\nldr p0,[x0]\n{target}\nrdffr p0.b\nstr p0,[x1]\nwrffr p1.b"
                    )
                    .unwrap();
                } else {
                    let (p, count) = if layout == "Z" { ("z", 32) } else { ("p", 16) };
                    for n in 0..count {
                        writeln!(a, "ldr {p}{n},[x0,#{n},mul vl]").unwrap();
                    }
                    writeln!(a, "{target}").unwrap();
                    for n in 0..count {
                        writeln!(a, "str {p}{n},[x1,#{n},mul vl]").unwrap();
                    }
                }
            } else {
                for n in 0..32 {
                    writeln!(a, "ldr q{n},[x0,#{}]", 16 * n).unwrap();
                }
                writeln!(a, "{target}").unwrap();
                for n in 0..32 {
                    writeln!(a, "str q{n},[x1,#{}]", 16 * n).unwrap();
                }
            }
            for n in 8..16 {
                writeln!(a, "ldr q{n},[sp,#{}]", (n - 8) * 16).unwrap();
            }
            writeln!(a, "add sp,sp,#128\nret").unwrap();
        } else {
            let (r, count, stride, mv) = match layout {
                "Xmm" => ("xmm", 16, 16, "movdqu"),
                "Ymm" | "Legacy" | "Vex" => ("ymm", 16, 32, "vmovdqu"),
                "Zmm" | "Evex128" | "Evex256" => ("zmm", 32, 64, "vmovdqu64"),
                "Mask" => ("k", 8, 2, "kmovw"),
                "Mask64" => ("k", 8, 8, "kmovq"),
                "Mmx" => ("mm", 8, 8, "movq"),
                "X87" => ("st", 8, 8, ""),
                _ => unreachable!(),
            };
            if matches!(layout, "X87" | "Mmx") {
                writeln!(a, "subq $520,%rsp\nfxsave64 (%rsp)\nfninit").unwrap();
            }
            if layout == "X87" {
                for n in (0..8).rev() {
                    writeln!(a, "fldt {}(%rdi)", n * 10).unwrap();
                }
                writeln!(a, "{target}").unwrap();
                for n in 0..8 {
                    writeln!(a, "fstpt {}(%rsi)", n * 10).unwrap();
                }
            } else {
                for n in 0..count {
                    writeln!(a, "{mv} {}(%rdi),%{r}{n}", stride * n).unwrap();
                }
                writeln!(a, "{target}").unwrap();
                for n in 0..count {
                    writeln!(a, "{mv} %{r}{n},{}(%rsi)", stride * n).unwrap();
                }
            }
            if layout == "Mmx" {
                writeln!(a, "emms").unwrap();
            }
            if matches!(layout, "X87" | "Mmx") {
                writeln!(a, "fxrstor64 (%rsp)\naddq $520,%rsp").unwrap();
            } else if gate != "Sse2" {
                writeln!(a, "vzeroupper").unwrap();
            }
            writeln!(a, "ret").unwrap();
        }
    }
    fn arm_cases(&mut self) {
        for i in 0..32 {
            let j = (i + 1) % 32;
            for (pref, layout) in [("b", "B"), ("h", "H"), ("s", "S"), ("d", "D"), ("q", "Q")] {
                self.row(
                    &format!("{pref}{i}"),
                    "load",
                    "Neon",
                    layout,
                    i,
                    &format!("ldr {pref}{i},[x0,#{}]", 16 * j),
                );
                self.row(
                    &format!("{pref}{i}"),
                    "store",
                    "Neon",
                    layout,
                    i,
                    &format!("str {pref}{i},[x1,#528]"),
                );
            }
            self.row(
                &format!("v{i}"),
                "copy",
                "Neon",
                "Q",
                i,
                &format!("mov v{i}.16b,v{j}.16b"),
            );
            self.row(
                &format!("v{i}"),
                "alias",
                "Neon",
                "Not",
                i,
                &format!("mvn v{i}.16b,v{i}.16b"),
            );
        }
        if !self.apple {
            self.asm.push_str(".arch armv8-a+sve\n");
        }
        for i in 0..32 {
            self.row(
                &format!("z{i}"),
                "copy",
                "Sve",
                "Z",
                i,
                &format!("mov z{i}.d,z{}.d", (i + 1) % 32),
            );
        }
        for i in 0..16 {
            self.row(
                &format!("p{i}"),
                "copy",
                "Sve",
                "P",
                i,
                &format!("mov p{i}.b,p{}.b", (i + 1) % 16),
            );
        }
        self.row("ffr", "write", "Sve", "Ffr", 0, "wrffr p0.b");
    }
    fn x86_cases(&mut self) {
        for i in 0..16 {
            let j = (i + 1) % 16;
            self.row(
                &format!("xmm{i}"),
                "copy",
                "Sse2",
                "Xmm",
                i,
                &format!("movdqa %xmm{j},%xmm{i}"),
            );
            self.row(
                &format!("xmm{i}"),
                "legacy_preserve",
                "Avx",
                "Legacy",
                i,
                &format!("movaps %xmm{j},%xmm{i}"),
            );
            self.row(
                &format!("xmm{i}"),
                "vex_clear",
                "Avx",
                "Vex",
                i,
                &format!("vmovaps %xmm{j},%xmm{i}"),
            );
            self.row(
                &format!("ymm{i}"),
                "copy",
                "Avx",
                "Ymm",
                i,
                &format!("vmovaps %ymm{j},%ymm{i}"),
            );
        }
        for i in 0..32 {
            let j = (i + 1) % 32;
            self.row(
                &format!("zmm{i}"),
                "copy",
                "Avx512",
                "Zmm",
                i,
                &format!("vmovdqa64 %zmm{j},%zmm{i}"),
            );
            for (pref, bank) in [("xmm", "Evex128"), ("ymm", "Evex256")] {
                self.row(
                    &format!("{pref}{i}"),
                    "evex_clear",
                    "Avx512vl",
                    bank,
                    i,
                    &format!("vmovdqa64 %{pref}{j},%{pref}{i}"),
                );
            }
        }
        for i in 0..8 {
            let j = (i + 1) % 8;
            self.row(
                &format!("k{i}"),
                "copy64",
                "Avx512bw",
                "Mask64",
                i,
                &format!("kmovq %k{j},%k{i}"),
            );
            self.row(
                &format!("k{i}"),
                "copy",
                "Avx512",
                "Mask",
                i,
                &format!("kmovw %k{j},%k{i}"),
            );
            self.row(
                &format!("mm{i}"),
                "copy",
                "Mmx",
                "Mmx",
                i,
                &format!("movq %mm{j},%mm{i}"),
            );
            self.row(
                &format!("st{i}"),
                "swap",
                "X87",
                "X87",
                i,
                &format!("fxch %st({i})"),
            );
        }
    }
}
pub fn generate() -> PathBuf {
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    let mut g = Gen {
        asm: ".text\n".into(),
        decl: String::new(),
        rows: String::new(),
        arm: env::var("CARGO_CFG_TARGET_ARCH").unwrap() == "aarch64",
        apple: env::var("CARGO_CFG_TARGET_OS").unwrap() == "macos",
    };
    if g.arm {
        g.arm_cases()
    } else {
        g.x86_cases()
    }
    if !g.apple {
        g.asm.push_str(".section .note.GNU-stack,\"\",%progbits\n");
    }
    let file = out.join("vreg_probes.S");
    fs::write(&file, g.asm).unwrap();
    fs::write(out.join("vreg_decl.inc"), g.decl).unwrap();
    fs::write(out.join("vreg_cases.inc"), g.rows).unwrap();
    file
}
