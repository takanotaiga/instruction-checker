fn main() {
    println!("cargo:rerun-if-changed=cpp");
    cc::Build::new()
        .cpp(true)
        .std("c++20")
        .opt_level(0)
        .flag_if_supported("-pthread")
        .file("cpp/suite.cpp")
        .compile("checks");
}
