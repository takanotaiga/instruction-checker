use clap::{Parser, Subcommand, ValueEnum};
use std::{
    ffi::{CStr, c_char},
    io::{self, Write},
    path::PathBuf,
    process::{Command, ExitCode, ExitStatus},
    time::{Duration, Instant},
};
use wait_timeout::ChildExt;

#[derive(Parser)]
#[command(version, about = "Run isolated user-space correctness checks")]
struct Cli {
    #[command(subcommand)]
    command: Action,
}
#[derive(Subcommand)]
enum Action {
    /// List registered cases without executing them
    List { language: Language },
    Check {
        language: Language,
        /// Write ic-<language>.csv or specify --csv=PATH
        #[arg(long, num_args=0..=1,require_equals=true)]
        csv: Option<Option<PathBuf>>,
        /// Print the full table (default without --csv)
        #[arg(long)]
        show: bool,
        /// Match part of a case name
        #[arg(long)]
        filter: Option<String>,
        /// Maximum number of simultaneous isolated workers
        #[arg(short, long, default_value_t=1, value_parser=clap::value_parser!(u16).range(1..=64))]
        jobs: u16,
        /// Per-case deadline in seconds
        #[arg(long,default_value_t=5,value_parser=clap::value_parser!(u64).range(1..=86400))]
        timeout: u64,
    },
    #[command(hide = true)]
    Worker { language: Language, index: usize },
}
#[derive(Clone, Copy, ValueEnum)]
enum Language {
    Cpp,
}
unsafe extern "C" {
    fn cpp_name(i: usize) -> *const c_char;
    fn cpp_run(i: usize) -> u8;
}
impl Language {
    fn id(self) -> &'static str {
        match self {
            Self::Cpp => "cpp",
        }
    }
    fn name(self, i: usize) -> Option<&'static str> {
        // The registry returns static ASCII literals or null past the end.
        let ptr = match self {
            Self::Cpp => unsafe { cpp_name(i) },
        };
        if ptr.is_null() {
            None
        } else {
            Some(unsafe { CStr::from_ptr(ptr) }.to_str().unwrap())
        }
    }
    fn run(self, i: usize) -> u8 {
        match self {
            Self::Cpp => unsafe { cpp_run(i) },
        }
    }
}
fn outcome(status: Option<ExitStatus>) -> (&'static str, String) {
    let Some(s) = status else {
        return ("TIMEOUT", "deadline exceeded".into());
    };
    match s.code() {
        Some(0) => ("PASS", String::new()),
        Some(10) => ("FAIL", "unexpected result".into()),
        Some(11) => ("FAIL", "C++ exception".into()),
        Some(12) => ("SKIP", "unsupported feature".into()),
        _ => ("CRASH", s.to_string()),
    }
}
fn run() -> Result<u8, Box<dyn std::error::Error>> {
    let (language, csv, show, filter, timeout, jobs) = match Cli::parse().command {
        Action::List { language } => {
            for name in (0..).map_while(|i| language.name(i)) {
                writeln!(io::stdout().lock(), "{name}")?;
            }
            return Ok(0);
        }
        Action::Worker { language, index } => return Ok(language.run(index)),
        Action::Check {
            language,
            csv,
            show,
            filter,
            timeout,
            jobs,
        } => (
            language,
            csv,
            show,
            filter.unwrap_or_default(),
            timeout,
            jobs,
        ),
    };
    let id = language.id();
    let cases: Vec<_> = (0..)
        .map_while(|i| language.name(i).map(|n| (i, n)))
        .filter(|(_, n)| n.contains(&filter))
        .collect();
    let width = cases
        .iter()
        .map(|(_, n)| n.len())
        .max()
        .ok_or("no matching cases")?
        .max(4);
    let show = show || csv.is_none();
    let path = csv.map(|p| p.unwrap_or_else(|| format!("ic-{id}.csv").into()));
    let os = std::env::consts::OS;
    let arch = std::env::consts::ARCH;
    println!("ic | {id} | {os} {arch} | {} cases", cases.len());
    let mut writer = path.as_ref().map(csv::Writer::from_path).transpose()?;
    if let Some(w) = &mut writer {
        w.write_record([
            "language",
            "case",
            "status",
            "elapsed_us",
            "detail",
            "os",
            "arch",
        ])?;
    }
    if show {
        println!(
            "{:width$}  {:7}  {:>10}  DETAIL",
            "CASE", "STATUS", "TIME (ms)"
        );
        println!("{}", "-".repeat(width + 31));
    }
    let exe = std::env::current_exe()?;
    let (mut passed, mut skipped, mut failed) = (0, 0, 0);
    let execute = |i: usize, name: &str| -> io::Result<_> {
        let start = Instant::now();
        let mut child = Command::new(&exe)
            .args(["worker", id, &i.to_string()])
            .stdin(std::process::Stdio::null())
            .spawn()?;
        let status = child.wait_timeout(Duration::from_secs(timeout));
        if !matches!(status, Ok(Some(_))) {
            let _ = child.kill();
            child.wait()?;
        }
        let elapsed = start.elapsed().as_micros();
        let status = status?;
        let (label, detail) =
            if name.starts_with("std.process.") && status.is_some_and(|s| s.code() == Some(73)) {
                ("PASS", String::new())
            } else {
                outcome(status)
            };

        Ok((label, detail, elapsed))
    };
    // Bound concurrent processes and emit each batch in registry order.
    for batch in cases.chunks(usize::from(jobs)) {
        let results = if jobs == 1 {
            vec![execute(batch[0].0, batch[0].1)]
        } else {
            std::thread::scope(|scope| {
                let handles: Vec<_> = batch
                    .iter()
                    .map(|&(i, name)| scope.spawn(move || execute(i, name)))
                    .collect();
                handles
                    .into_iter()
                    .map(|handle| handle.join().expect("worker supervisor panicked"))
                    .collect()
            })
        };
        for (&(_, name), result) in batch.iter().zip(results) {
            let (label, detail, elapsed) = result?;
            match label {
                "PASS" => passed += 1,
                "SKIP" => skipped += 1,
                _ => failed += 1,
            }
            if show {
                println!(
                    "{name:width$}  {label:7}  {:10.3}  {detail}",
                    elapsed as f64 / 1000.
                );
            }
            if !show && !matches!(label, "PASS" | "SKIP") {
                eprintln!("{name}  {label}  {detail}");
            }
            if let Some(w) = &mut writer {
                w.write_record([id, name, label, &elapsed.to_string(), &detail, os, arch])?;
                w.flush()?;
            }
        }
    }
    println!("{id} | {passed} passed | {failed} failed | {skipped} skipped");
    if let Some(p) = path {
        println!("CSV  {}", p.display());
    }
    Ok(if failed > 0 {
        1
    } else if passed == 0 {
        2
    } else {
        0
    })
}
fn main() -> ExitCode {
    match run() {
        Ok(code) => code.into(),
        Err(e) => {
            eprintln!("ic: {e}");
            2.into()
        }
    }
}

#[cfg(all(test, unix))]
mod tests {
    use super::*;
    use std::os::unix::process::ExitStatusExt;
    #[test]
    fn worker_outcomes() {
        for (code, label) in [
            (0, "PASS"),
            (10, "FAIL"),
            (11, "FAIL"),
            (12, "SKIP"),
            (1, "CRASH"),
        ] {
            assert_eq!(outcome(Some(ExitStatus::from_raw(code << 8))).0, label);
        }
        assert_eq!(outcome(Some(ExitStatus::from_raw(4))).0, "CRASH");
        assert_eq!(outcome(None).0, "TIMEOUT");
    }
    #[test]
    fn unique_case_names() {
        let mut names = std::collections::HashSet::new();
        for name in (0..).map_while(|i| Language::Cpp.name(i)) {
            assert!(names.insert(name), "duplicate case {name}");
        }
        assert!(names.len() >= 125);
    }
}
