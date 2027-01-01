// Keep the child output below a POSIX pipe buffer. Records are flushed before
// starting the next probe, so a crash or timeout identifies the active case.
use super::Language;
use std::io::{self, Read, Write};
use std::path::Path;
use std::process::{Command, Stdio};
use std::time::{Duration, Instant};
use wait_timeout::ChildExt;

pub type Case = (usize, &'static str);
pub type Outcome = (&'static str, String, u128);

pub fn eligible(name: &str) -> bool {
    // No process exits, changes to the global environment or standard streams.
    [
        "simd.arm64.",
        "simd.x86_64.",
        "fp.arm64.",
        "fp.x86_64.",
        "vreg.",
        "isa.",
        "reg.",
        "types.",
        "std.container.",
        "std.algorithm.",
        "std.execution.",
        "std.ranges.",
        "std.numeric.",
        "std.cmath.",
        "std.numbers.",
        "std.iterator.",
        "std.views.",
        "std.bit.",
        "std.bitset.",
        "std.charconv.",
        "std.complex.",
        "std.valarray.",
        "std.random.",
        "std.limits.",
        "std.chrono.",
        "std.type_traits.",
        "std.concepts.",
        "std.atomic.",
        "std.atomic_ref.",
    ]
    .iter()
    .any(|prefix| name.starts_with(prefix))
}

pub fn worker(lang: Language, first: usize, count: u16) -> io::Result<()> {
    let mut out = io::stdout().lock();
    for offset in 0..usize::from(count) {
        let start = Instant::now();
        let status = lang.run(first.saturating_add(offset));
        let us = start.elapsed().as_micros().min(u32::MAX as u128) as u32;
        let [a, b, c, d] = us.to_le_bytes();
        out.write_all(&[status, a, b, c, d])?;
        out.flush()?;
    }
    Ok(())
}

pub fn run(exe: &Path, id: &str, group: &[Case], deadline: Duration) -> io::Result<Vec<Outcome>> {
    let mut results = Vec::with_capacity(group.len());
    while results.len() < group.len() {
        let first = group[results.len()].0;
        let remaining = group.len() - results.len();
        let started = Instant::now();
        let mut child = Command::new(exe)
            .args(["batch", id, &first.to_string(), &remaining.to_string()])
            .stdin(Stdio::null())
            .stdout(Stdio::piped())
            .spawn()?;
        let status = child.wait_timeout(deadline);
        if !matches!(status, Ok(Some(_))) {
            let _ = child.kill();
            child.wait()?;
        }
        let status = status?;
        let mut buf = Vec::new();
        child.stdout.take().unwrap().read_to_end(&mut buf)?;
        let (records, tail) = buf.as_chunks::<5>();
        if !tail.is_empty() || records.len() > remaining {
            return Err(io::Error::other("invalid worker output"));
        }
        for &[code, a, b, c, d] in records {
            let (label, detail) = super::code_outcome(code.into());
            results.push((label, detail, u32::from_le_bytes([a, b, c, d]).into()));
        }
        if buf.len() == remaining * 5 {
            if !status.is_some_and(|s| s.success()) {
                return Err(io::Error::other("batch worker failed after last probe"));
            }
        } else {
            let reason = status
                .map(|s| s.to_string())
                .unwrap_or_else(|| "batch deadline exceeded".into());
            results.push((
                if status.is_none() { "TIMEOUT" } else { "CRASH" },
                reason,
                started.elapsed().as_micros(),
            ));
        }
    }
    Ok(results)
}
