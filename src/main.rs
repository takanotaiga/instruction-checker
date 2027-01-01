mod batch;
mod coverage;
use clap::{Parser, Subcommand, ValueEnum};
use std::{
    ffi::{CStr, c_char},
    io::{self, Read, Write},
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
    /// Show compiler and SDK feature checks with the first diagnostic
    Probes { language: Language },
    /// List registered cases without executing them
    List { language: Language },
    /// Run the native inventory and report coverage, or audit a previous CSV
    Coverage {
        language: Language,
        #[arg(long)]
        from: Option<PathBuf>,
        /// Show one line per mnemonic or register
        #[arg(long)]
        detail: bool,
    },
    /// Run isolated checks on the native CPU
    Check {
        language: Language,
        /// Write ic-<language>.csv or specify --csv=PATH
        #[arg(long, num_args=0..=1,require_equals=true)]
        csv: Option<Option<PathBuf>>,
        /// Print the full table (default without --csv)
        #[arg(long)]
        show: bool,
        /// Restrict an ISA or register run to a catalog group
        #[arg(long)]
        group: Option<String>,
        /// Match part of a case name
        #[arg(long)]
        filter: Option<String>,
        /// Maximum number of simultaneous isolated workers
        #[arg(short, long, default_value_t=1, value_parser=clap::value_parser!(u16).range(1..=64))]
        jobs: u16,
        /// Group up to 64 pure checks (default cpp 1, native 64)
        #[arg(long, value_parser=clap::value_parser!(u16).range(1..=64))]
        batch_size: Option<u16>,
        /// Per-worker deadline in seconds
        #[arg(long,default_value_t=5,value_parser=clap::value_parser!(u64).range(1..=86400))]
        timeout: u64,
    },
    #[command(hide = true)]
    Worker { language: Language, index: usize },
    #[command(hide = true)]
    Batch {
        language: Language,
        first: usize,
        #[arg(value_parser=clap::value_parser!(u16).range(1..=64))]
        count: u16,
    },
}
#[derive(Clone, Copy, ValueEnum, PartialEq, Eq)]
enum Language {
    Cpp,
    Isa,
    Reg,
    Simd,
    Fp,
    Vreg,
}
unsafe extern "C" {
    fn vector_name(id: u32, i: usize) -> *const c_char;
    fn vector_run(id: u32, i: usize) -> u8;
    fn native_name(reg: bool, i: usize) -> *const c_char;
    fn native_run(reg: bool, i: usize) -> u8;
    fn cpp_name(i: usize) -> *const c_char;
    fn cpp_run(i: usize) -> u8;
}
impl Language {
    fn id(self) -> &'static str {
        match self {
            Self::Cpp => "cpp",
            Self::Isa => "isa",
            Self::Reg => "reg",
            Self::Simd => "simd",
            Self::Fp => "fp",
            Self::Vreg => "vreg",
        }
    }
    fn vector_id(self) -> u32 {
        match self {
            Self::Simd => 0,
            Self::Fp => 1,
            Self::Vreg => 2,
            _ => unreachable!(),
        }
    }
    fn name(self, i: usize) -> Option<&'static str> {
        // The registry returns static ASCII literals or null past the end.
        let ptr = match self {
            Self::Cpp => unsafe { cpp_name(i) },
            Self::Simd | Self::Fp | Self::Vreg => unsafe { vector_name(self.vector_id(), i) },
            Self::Isa | Self::Reg => unsafe { native_name(self == Self::Reg, i) },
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
            Self::Simd | Self::Fp | Self::Vreg => unsafe { vector_run(self.vector_id(), i) },
            Self::Isa | Self::Reg => unsafe { native_run(self == Self::Reg, i) },
        }
    }
}
fn outcome(status: Option<ExitStatus>) -> (&'static str, String) {
    let Some(s) = status else {
        return ("TIMEOUT", "deadline exceeded".into());
    };
    s.code()
        .map(code_outcome)
        .unwrap_or_else(|| ("CRASH", s.to_string()))
}
fn code_outcome(code: i32) -> (&'static str, String) {
    match code {
        0 => ("PASS", String::new()),
        10 => ("FAIL", "unexpected result".into()),
        11 => ("FAIL", "C++ exception".into()),
        12 => (
            "SKIP",
            "API unavailable in this build (ic probes cpp)".into(),
        ),
        14 => ("SKIP", "unavailable runtime prerequisite".into()),
        13 => ("SKIP", "CPU extension not advertised by host OS".into()),
        _ => ("CRASH", format!("exit status: {code}")),
    }
}
fn run() -> Result<u8, Box<dyn std::error::Error>> {
    let mut coverage_request = None;
    let (language, csv, show, filter, timeout, jobs, batch_size, group) = match Cli::parse().command
    {
        Action::Coverage {
            language,
            from,
            detail,
        } => {
            let mut audit = coverage::Audit::new(language)?;
            if let Some(path) = from {
                audit.load(&path)?;
                return Ok(audit.report(detail));
            }
            coverage_request = Some((audit, detail));
            (language, None, false, String::new(), 5, 4, 64, None)
        }
        Action::Probes { .. } => {
            print!("{}", include_str!(concat!(env!("OUT_DIR"), "/probes.txt")));
            return Ok(0);
        }
        Action::List { language } => {
            for name in (0..).map_while(|i| language.name(i)) {
                writeln!(io::stdout().lock(), "{name}")?;
            }
            return Ok(0);
        }
        Action::Batch {
            language,
            first,
            count,
        } => {
            batch::worker(language, first, count)?;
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
            batch_size,
            group,
        } => (
            language,
            csv,
            show,
            filter.unwrap_or_default(),
            timeout,
            jobs,
            batch_size.unwrap_or(if language == Language::Cpp { 1 } else { 64 }),
            group,
        ),
    };
    let id = language.id();
    let selected = if let Some(group) = group {
        Some((coverage::Audit::new(language)?, group))
    } else {
        None
    };
    let cases: Vec<_> = (0..)
        .map_while(|i| language.name(i).map(|n| (i, n)))
        .filter(|(_, n)| {
            n.contains(&filter)
                && selected
                    .as_ref()
                    .is_none_or(|(a, g)| a.group(n) == Some(g.as_str()))
        })
        .collect();
    let width = cases
        .iter()
        .map(|(_, n)| n.len())
        .max()
        .ok_or("no matching cases")?
        .max(4);
    let show = coverage_request.is_none() && (show || csv.is_none());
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
        let mut cmd = Command::new(&exe);
        cmd.args(["worker", id, &i.to_string()])
            .stdin(std::process::Stdio::null());
        // Native instruction probes emit at most one short diagnostic record.
        if language != Language::Cpp || name.starts_with("cpu.") || name.starts_with("simd.") {
            cmd.stderr(std::process::Stdio::piped());
        }
        let mut child = cmd.spawn()?;
        let status = child.wait_timeout(Duration::from_secs(timeout));
        if !matches!(status, Ok(Some(_))) {
            let _ = child.kill();
            child.wait()?;
        }
        let elapsed = start.elapsed().as_micros();
        let status = status?;
        let (label, mut detail) =
            if name.starts_with("std.process.") && status.is_some_and(|s| s.code() == Some(73)) {
                ("PASS", String::new())
            } else {
                outcome(status)
            };

        if let Some(mut stream) = child.stderr.take() {
            let mut msg = String::new();
            stream.read_to_string(&mut msg)?;
            if !msg.trim().is_empty() {
                if !detail.is_empty() {
                    detail.push_str(" | ");
                }
                detail.push_str(&msg.trim().replace(['\n', '\r'], " "));
            }
        }
        Ok((label, detail, elapsed))
    };
    // Only contiguous registry IDs can be passed as a range to a child.
    let mut groups = Vec::new();
    let mut rest = cases.as_slice();
    while let Some(&(first, name)) = rest.first() {
        let mut n = 1;
        if batch::eligible(name) {
            while n < usize::from(batch_size)
                && n < rest.len()
                && rest[n].0 == first + n
                && batch::eligible(rest[n].1)
            {
                n += 1;
            }
        }
        groups.push(&rest[..n]);
        rest = &rest[n..];
    }
    let supervise = |group: &[batch::Case]| -> io::Result<Vec<batch::Outcome>> {
        if group.len() == 1 {
            return Ok(vec![execute(group[0].0, group[0].1)?]);
        }
        batch::run(&exe, id, group, Duration::from_secs(timeout))
    };
    for chunk in groups.chunks(usize::from(jobs)) {
        let output = if jobs == 1 {
            vec![supervise(chunk[0])]
        } else {
            std::thread::scope(|scope| {
                let handles: Vec<_> = chunk
                    .iter()
                    .map(|group| scope.spawn(|| supervise(group)))
                    .collect();
                handles
                    .into_iter()
                    .map(|h| h.join().expect("worker supervisor panicked"))
                    .collect()
            })
        };
        for (group, result) in chunk.iter().zip(output) {
            for (&(_, name), (label, detail, elapsed)) in group.iter().zip(result?) {
                if let Some((audit, _)) = &mut coverage_request {
                    audit.record(name, label)?;
                }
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
    }
    println!("{id} | {passed} passed | {failed} failed | {skipped} skipped");
    if let Some(p) = path {
        println!("CSV  {}", p.display());
    }
    if let Some((audit, detail)) = coverage_request {
        return Ok(audit.report(detail));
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
            (13, "SKIP"),
            (14, "SKIP"),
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
