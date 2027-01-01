fn main() {
    println!("cargo:rerun-if-changed=cpp");
    cc::Build::new()
        .cpp(true)
        .std("c++20")
        .opt_level(0)
        .flag_if_supported("-pthread")
        .files([
            "cpp/registry.cpp",
            "cpp/suite.cpp",
            "cpp/scalars.cpp",
            "cpp/algorithms.cpp",
            "cpp/containers.cpp",
            "cpp/library.cpp",
        ])
        .compile("checks");
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux")
        && std::process::Command::new("pkg-config")
            .args(["--exists", "tbb"])
            .status()
            .is_ok_and(|s| s.success())
    {
        println!("cargo:rustc-link-lib=tbb");
    }
}
