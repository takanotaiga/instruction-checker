mod build_alg;
mod build_reg;
mod build_vector;
use std::io::Write;
use std::{env, fs, path::PathBuf, process::Command};

// Availability depends on the SDK and standard library, even on the same OS.
// Compile the actual expression instead of inferring support from the OS name.
fn probe(build: &mut cc::Build, key: &str, source: &str) {
    let path = PathBuf::from(env::var_os("OUT_DIR").unwrap()).join(format!("{key}.cpp"));
    fs::write(&path, source).unwrap();
    let mut compiler = build.get_compiler().to_command();
    if key.starts_with("IC_LINK_") {
        compiler.arg("-o").arg(path.with_extension("probe"));
    } else {
        compiler.arg("-fsyntax-only");
    }
    let output = compiler.arg(&path).output().unwrap();
    let stderr = String::from_utf8_lossy(&output.stderr);
    let mut report = fs::OpenOptions::new()
        .append(true)
        .open(path.with_file_name("probes.txt"))
        .unwrap();
    if output.status.success() {
        writeln!(report, "{key:<36} YES").unwrap();
        build.define(key, None);
    } else {
        let error = stderr
            .lines()
            .find_map(|s| s.split_once("undefined reference to ").map(|(_, e)| e))
            .or_else(|| {
                stderr
                    .lines()
                    .find_map(|s| s.split_once("error: ").map(|(_, e)| e))
            })
            .unwrap_or("compiler rejected expression");
        writeln!(report, "{key:<36} NO   {error}").unwrap();
    }
}

fn main() {
    println!("cargo:rerun-if-changed=cpp");
    println!("cargo:rerun-if-changed=build_alg.rs");
    fs::write(
        PathBuf::from(env::var_os("OUT_DIR").unwrap()).join("probes.txt"),
        "",
    )
    .unwrap();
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
        "IC_POINTER_SAFETY",
        "#include <memory>\nvoid f(){(void)std::get_pointer_safety();}",
    );
    for (key, source) in [
        (
            "IC_SYNCBUF",
            "#include <syncstream>\n#include <sstream>\nvoid f(){std::ostringstream b;std::osyncstream s(b);s<<std::emit_on_flush; s.emit();}",
        ),
        (
            "IC_SHARED_ATOMIC",
            "#include <memory>\n#include <atomic>\nvoid f(){std::atomic<std::shared_ptr<int>> a; (void)a.load();a.wait(nullptr);}",
        ),
        (
            "IC_WEAK_ATOMIC",
            "#include <memory>\n#include <atomic>\nvoid f(){std::atomic<std::weak_ptr<int>> a; (void)a.load();a.wait({});}",
        ),
        (
            "IC_LAYOUT",
            "#include <type_traits>\nstruct A{int a;};struct B{int b;};constexpr bool x=std::is_layout_compatible_v<A,B>;",
        ),
        (
            "IC_CORRESPONDING",
            "#include <type_traits>\nstruct A{int a;};struct B{int b;};constexpr bool x=std::is_corresponding_member(&A::a,&B::b);",
        ),
        (
            "IC_INTERCONVERT_BASE",
            "#include <type_traits>\nstruct A{int a;};struct B:A{};constexpr bool x=std::is_pointer_interconvertible_base_of_v<A,B>;",
        ),
        (
            "IC_INTERCONVERT_FIELD",
            "#include <type_traits>\nstruct A{int a;};constexpr bool x=std::is_pointer_interconvertible_with_class(&A::a);",
        ),
    ] {
        probe(&mut build, key, source);
    }
    for symbol in [
        "mbrtoc8", "c8rtomb", "mbrtoc16", "c16rtomb", "mbrtoc32", "c32rtomb",
    ] {
        probe(
            &mut build,
            &format!("IC_{}", symbol.to_uppercase()),
            &format!("#include <cuchar>\nvoid f(){{(void)&std::{symbol};}}"),
        );
    }
    // Some libstdc++ versions declare a constructor but omit its symbol.
    for (suffix, ty) in [("CHAR", "char"), ("WCHAR", "wchar_t")] {
        probe(
            &mut build,
            &format!("IC_LINK_TIME_PUT_{suffix}"),
            &format!(
                "#include <locale>\n#include <string>\nint main(){{std::locale l(std::locale::classic(),new std::time_put_byname<{ty}>(std::string(\"C\")));}}"
            ),
        );
    }
    build_alg::configure(&mut build);
    println!("cargo:rerun-if-changed=build_reg.rs");
    println!("cargo:rerun-if-changed=build_vector.rs");
    let assembly = build_reg::configure(&mut build);
    let vectors = build_vector::generate();
    build
        .files([
            "cpp/platform.cpp",
            "cpp/vector_registry.cpp",
            "cpp/vector_arm.cpp",
            "cpp/vector_sveextra.cpp",
            "cpp/vector_svefp.cpp",
            "cpp/vector_sve2.cpp",
            "cpp/vector_svemem.cpp",
            "cpp/vector_sve.cpp",
            "cpp/vector_x86.cpp",
            "cpp/vector_extra.cpp",
            "cpp/vector_legacy.cpp",
            "cpp/vector_regs.cpp",
            "cpp/registers.cpp",
            "cpp/isa_arm.cpp",
            "cpp/isa_x86.cpp",
            "cpp/isa_system.cpp",
            "cpp/isa_control.cpp",
            "cpp/isa_rare.cpp",
            "cpp/registry.cpp",
            "cpp/suite.cpp",
            "cpp/scalars.cpp",
            "cpp/algorithms.cpp",
            "cpp/containers.cpp",
            "cpp/library.cpp",
        ])
        .compile("checks");
    cc::Build::new()
        .file(assembly)
        .file(vectors)
        .compile("reg_probes");
    if env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux")
        && Command::new("pkg-config")
            .args(["--exists", "tbb"])
            .status()
            .is_ok_and(|s| s.success())
    {
        println!("cargo:rustc-link-lib=tbb");
    }
}
