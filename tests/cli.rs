use std::{fs, process::Command};
const IC: &str = env!("CARGO_BIN_EXE_ic");
#[test]
fn default_csv_and_table() {
    let dir = std::env::temp_dir().join(format!("ic-test-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let out = Command::new(IC)
        .current_dir(&dir)
        .args([
            "check",
            "cpp",
            "--csv",
            "--show",
            "--filter",
            "language.spaceship",
        ])
        .output()
        .unwrap();
    assert!(out.status.success(), "{out:?}");
    let table = String::from_utf8(out.stdout).unwrap();
    assert!(table.contains("language.spaceship") && table.contains("PASS"));
    let bytes = fs::read(dir.join("ic-cpp.csv")).unwrap();
    fs::remove_file(dir.join("ic-cpp.csv")).unwrap();
    fs::remove_dir(dir).unwrap();
    let mut csv = csv::Reader::from_reader(&bytes[..]);
    let mut rows = csv.records();
    let row = rows.next().unwrap().unwrap();
    assert_eq!(&row[1], "language.spaceship");
    assert_eq!(&row[2], "PASS");
    assert!(rows.next().is_none());
}
#[test]
fn empty_selection_is_an_error() {
    let out = Command::new(IC)
        .args(["check", "cpp", "--filter", "no_such_case"])
        .output()
        .unwrap();
    assert_eq!(out.status.code(), Some(2));
}
#[test]
#[cfg(any(target_arch = "x86_64", target_arch = "aarch64"))]
fn native_simd() {
    let out = Command::new(IC)
        .args(["check", "cpp", "--filter", "simd."])
        .output()
        .unwrap();
    assert!(out.status.success(), "{out:?}");
    let text = String::from_utf8(out.stdout).unwrap();
    let baseline = if cfg!(target_arch = "x86_64") {
        "simd.sse2"
    } else {
        "simd.neon"
    };
    assert!(
        text.lines()
            .any(|s| s.starts_with(baseline) && s.contains("PASS"))
    );
}

#[test]
fn parallel_cases_match_registry_in_order() {
    let list = Command::new(IC).args(["list", "cpp"]).output().unwrap();
    assert!(list.status.success());
    let manifest = String::from_utf8(list.stdout).unwrap();
    let names: Vec<_> = manifest
        .lines()
        .filter(|n| n.starts_with("std.process."))
        .collect();
    assert!(names.len() >= 5);
    let output = Command::new(IC)
        .args(["check", "cpp", "--filter", "std.process.", "-j", "3"])
        .output()
        .unwrap();
    assert!(output.status.success(), "{output:?}");
    let table = String::from_utf8(output.stdout).unwrap();
    let actual: Vec<_> = table
        .lines()
        .filter(|l| l.starts_with("std.process."))
        .map(|l| l.split_whitespace().next().unwrap())
        .collect();
    assert_eq!(actual, names);
}

#[test]
fn operator_conditions_have_distinct_names() {
    let list = Command::new(IC).args(["list", "cpp"]).output().unwrap();
    assert!(list.status.success());
    let names = String::from_utf8(list.stdout).unwrap();
    for ty in [
        "int8_t", "uint8_t", "int16_t", "uint16_t", "int32_t", "uint32_t", "int64_t", "uint64_t",
    ] {
        for op in [
            "add.normal",
            "add.zero",
            "add_assign.normal",
            "equal.same",
            "equal.different",
            "shift_left_assign.normal",
        ] {
            let key = format!("types.{ty}.{op}");
            assert!(names.lines().any(|name| name == key), "{key}");
        }
    }
}

#[test]
fn batches_preserve_per_condition_results() {
    let results = |size: &str| {
        let output = Command::new(IC)
            .args([
                "check",
                "cpp",
                "--filter",
                "types.int64_t.add.",
                "--batch-size",
                size,
            ])
            .output()
            .unwrap();
        assert!(output.status.success(), "{output:?}");
        String::from_utf8(output.stdout)
            .unwrap()
            .lines()
            .filter(|s| s.starts_with("types."))
            .map(|s| s.split_whitespace().take(2).collect::<Vec<_>>().join(" "))
            .collect::<Vec<_>>()
    };
    let single = results("1");
    assert!(single.len() >= 4);
    assert_eq!(single, results("64"));
}

#[test]
fn compiler_probes_are_inspectable() {
    let output = Command::new(IC).args(["probes", "cpp"]).output().unwrap();
    assert!(output.status.success());
    let text = String::from_utf8(output.stdout).unwrap();
    for key in [
        "IC_POLICY_SEQ",
        "IC_LINK_TIME_PUT_WCHAR",
        "IC_MBRTOC8",
        "IC_SYNCBUF",
    ] {
        let line = text
            .lines()
            .find(|line| line.split_whitespace().next() == Some(key))
            .unwrap();
        assert!(line.ends_with("YES") || line.contains("NO   "));
    }
}

#[test]
fn native_os_and_instruction_cases_are_registered() {
    let list = Command::new(IC).args(["list", "cpp"]).output().unwrap();
    assert!(list.status.success());
    let names = String::from_utf8(list.stdout).unwrap();
    assert!(
        names
            .lines()
            .any(|n| n == "os.memory.mprotect.none_restore")
    );
    let count = |p: &str| names.lines().filter(|n| n.starts_with(p)).count();
    if cfg!(target_arch = "aarch64") {
        assert_eq!(count("simd.neon.ld"), 42);
        assert_eq!(count("simd.neon.st"), 42);
        assert_eq!(count("cpu.arm64.fp."), 966);
        assert_eq!(count("cpu.arm64.flags."), 384);
        assert_eq!(count("cpu.arm64.atomic."), 13);
    }
    if cfg!(all(target_arch = "x86_64", target_os = "linux")) {
        assert_eq!(count("cpu.x86.tsc."), 4);
        for op in [
            "bmi1.bextr",
            "bmi1.tzcnt",
            "bmi2.shlx",
            "bmi2.shrx",
            "bmi2.sarx",
            "bmi2.pext",
            "bmi2.pdep",
            "lzcnt",
            "popcnt",
            "movbe.load",
            "movbe.store",
        ] {
            for bits in [32, 64] {
                assert!(count(&format!("cpu.x86.{op}.u{bits}.")) > 0);
            }
        }
    }
}

#[test]
fn register_csv_is_audited_and_incomplete_results_are_rejected() {
    let file = std::env::temp_dir().join(format!("ic-reg-{}.csv", std::process::id()));
    let csv_arg = format!("--csv={}", file.display());
    let run = Command::new(IC)
        .args(["check", "reg", &csv_arg, "-j", "2", "--batch-size", "32"])
        .output()
        .unwrap();
    assert!(run.status.success(), "{run:?}");
    let audit = || {
        Command::new(IC)
            .args(["coverage", "reg", "--from"])
            .arg(&file)
            .output()
            .unwrap()
    };
    let full = audit();
    assert!(full.status.success(), "{full:?}");
    assert!(String::from_utf8_lossy(&full.stdout).contains("100.00%"));
    let mut content = fs::read_to_string(&file).unwrap();
    let last = content.trim_end().rfind('\n').unwrap();
    content.truncate(last + 1);
    fs::write(&file, content).unwrap();
    let partial = audit();
    fs::remove_file(&file).unwrap();
    assert_eq!(partial.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&partial.stdout).contains("NOT_RUN"));
}
#[test]
fn isa_group_preserves_instruction_boundaries() {
    let out = Command::new(IC)
        .args([
            "check",
            "isa",
            "--group",
            "arithmetic",
            "--filter",
            ".add.",
            "--batch-size",
            "64",
        ])
        .output()
        .unwrap();
    assert!(out.status.success(), "{out:?}");
    let text = String::from_utf8(out.stdout).unwrap();
    let cases: Vec<_> = text
        .lines()
        .filter(|line| line.starts_with("isa."))
        .collect();
    assert!(
        !cases.is_empty()
            && cases
                .iter()
                .all(|s| s.contains(".add.") && s.contains("PASS"))
    );
}

#[test]
fn vector_registers_have_separate_alias_and_width_checks() {
    let list = Command::new(IC).args(["list", "vreg"]).output().unwrap();
    assert!(list.status.success());
    let names = String::from_utf8(list.stdout).unwrap();
    let expected: &[&str] = if cfg!(target_arch = "aarch64") {
        &[
            "v31.alias",
            "v31.copy",
            "b0.load",
            "h1.store",
            "s30.load",
            "d7.store",
            "q31.store",
            "z31.copy",
            "p15.copy",
            "ffr.write",
        ]
    } else {
        &[
            "xmm15.legacy_preserve",
            "xmm15.vex_clear",
            "xmm31.evex_clear",
            "ymm31.evex_clear",
            "zmm31.copy",
            "k7.copy64",
            "st7.swap",
            "mm7.copy",
        ]
    };
    for key in expected {
        assert!(
            names.lines().any(|name| name.ends_with(&format!(".{key}"))),
            "{key}"
        );
    }
}

#[test]
fn vector_and_scalar_fp_add_are_distinct_and_pass() {
    let names = if cfg!(target_arch = "aarch64") {
        ["fadd", "fadd"]
    } else {
        ["addps", "addss"]
    };
    for (suite, op) in ["simd", "fp"].into_iter().zip(names) {
        let group = if cfg!(target_arch = "aarch64") {
            if suite == "simd" { "advsimd" } else { "scalar" }
        } else {
            "sse"
        };
        let result = Command::new(IC)
            .args([
                "check",
                suite,
                "--group",
                group,
                "--filter",
                &format!(".{op}."),
                "--batch-size",
                "4",
            ])
            .output()
            .unwrap();
        assert!(result.status.success(), "{result:?}");
        let text = String::from_utf8(result.stdout).unwrap();
        assert!(
            text.lines()
                .any(|s| s.starts_with(&format!("{suite}.")) && s.contains("PASS"))
        );
        assert!(!text.contains("SKIP"));
    }
}
