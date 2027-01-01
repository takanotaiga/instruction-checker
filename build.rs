use std::{env, fs, path::PathBuf, process::Command};

// Availability depends on the SDK and standard library, even on the same OS.
// Compile the actual expression instead of inferring support from the OS name.
fn probe(build: &mut cc::Build, key: &str, source: &str) {
    let path = PathBuf::from(env::var_os("OUT_DIR").unwrap()).join(format!("{key}.cpp"));
    fs::write(&path, source).unwrap();
    let output = build
        .get_compiler()
        .to_command()
        .arg("-fsyntax-only")
        .arg(&path)
        .output()
        .unwrap();
    if output.status.success() {
        build.define(key, None);
    }
}

fn main() {
    println!("cargo:rerun-if-changed=cpp");
    let mut build = cc::Build::new();
    build
        .cpp(true)
        .std("c++20")
        .opt_level(0)
        .flag_if_supported("-pthread")
        // Some C++20 tests intentionally exercise deprecated interfaces.
        .flag_if_supported("-Wno-deprecated-declarations");
    for (key, ty) in [
        ("IC_PARSE_FLOAT", "float"),
        ("IC_PARSE_DOUBLE", "double"),
        ("IC_PARSE_EXTENDED", "long double"),
    ] {
        probe(
            &mut build,
            key,
            &format!(
                "#include <charconv>\nvoid check(const char* p){{ {ty} n; (void)std::from_chars(p,p,n); }}"
            ),
        );
    }
    probe(
        &mut build,
        "IC_CUCHAR",
        "#include <cuchar>\nvoid f(){(void)&std::mbrtoc16;(void)&std::c16rtomb;(void)&std::mbrtoc32;(void)&std::c32rtomb;}",
    );
    probe(
        &mut build,
        "IC_QUICK_EXIT",
        "#include <cstdlib>\nvoid f(){(void)&std::at_quick_exit;(void)&std::quick_exit;}",
    );
    probe(
        &mut build,
        "IC_IS_CLOCK",
        "#include <chrono>\nstatic_assert(std::chrono::is_clock_v<std::chrono::system_clock>);",
    );
    probe(
        &mut build,
        "IC_C8",
        "#include <cuchar>\nvoid f(){(void)&std::mbrtoc8;(void)&std::c8rtomb;}",
    );
    probe(
        &mut build,
        "IC_POINTER_SAFETY",
        "#include <memory>\nvoid f(){(void)std::get_pointer_safety();}",
    );
    build
        .files([
            "cpp/registry.cpp",
            "cpp/suite.cpp",
            "cpp/scalars.cpp",
            "cpp/algorithms.cpp",
            "cpp/containers.cpp",
            "cpp/library.cpp",
        ])
        .compile("checks");
    if env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux")
        && Command::new("pkg-config")
            .args(["--exists", "tbb"])
            .status()
            .is_ok_and(|s| s.success())
    {
        println!("cargo:rustc-link-lib=tbb");
    }
}
