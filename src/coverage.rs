// Denominators come from the versioned catalog, never from the test registry.
use super::Language;
use std::{
    collections::{BTreeMap, HashSet},
    error::Error,
    path::Path,
};
type Result<T> = std::result::Result<T, Box<dyn Error>>;

#[derive(Default)]
struct Entry {
    group: String,
    feature: String,
    registered: usize,
    pass: usize,
    skip: usize,
    failures: usize,
    excluded: bool,
}
impl Entry {
    fn status(&self) -> &'static str {
        if self.excluded {
            "ABI_RESERVED"
        } else if self.registered == 0 {
            "UNIMPLEMENTED"
        } else if self.failures > 0 {
            "FAILED"
        } else if self.pass + self.skip < self.registered {
            "NOT_RUN"
        } else if self.skip == self.registered {
            "UNSUPPORTED"
        } else if self.skip > 0 {
            "PARTIAL"
        } else {
            "PASS"
        }
    }
}
pub struct Audit {
    language: Language,
    entries: BTreeMap<String, Entry>,
    cases: BTreeMap<&'static str, String>,
    seen: HashSet<String>,
}
const ARM: bool = cfg!(target_arch = "aarch64");
fn catalog(language: Language) -> Result<BTreeMap<String, Entry>> {
    let mut entries = BTreeMap::new();
    let mut add = |name: &str, group: &str, feature: &str, excluded: bool| {
        assert!(
            entries
                .insert(
                    name.to_string(),
                    Entry {
                        group: group.into(),
                        feature: feature.into(),
                        excluded,
                        ..Entry::default()
                    }
                )
                .is_none(),
            "duplicate catalog entry {name}"
        );
    };
    match language {
        Language::Cpp => return Err("choose isa, reg, simd, fp or vreg".into()),
        Language::Vreg => {
            let banks: &[(&str, usize, &str)] = if ARM {
                &[
                    ("v", 32, "base"),
                    ("q", 32, "base"),
                    ("d", 32, "base"),
                    ("s", 32, "base"),
                    ("h", 32, "base"),
                    ("b", 32, "base"),
                    ("z", 32, "sve"),
                    ("p", 16, "sve"),
                ]
            } else {
                &[
                    ("xmm", 32, "base"),
                    ("ymm", 32, "avx"),
                    ("zmm", 32, "avx512f"),
                    ("k", 8, "avx512f"),
                    ("mm", 8, "base"),
                    ("st", 8, "base"),
                ]
            };
            for &(prefix, count, gate) in banks {
                for i in 0..count {
                    let feature = if matches!(prefix, "xmm" | "ymm") && i >= 16 {
                        "avx512vl"
                    } else {
                        gate
                    };
                    add(&format!("{prefix}{i}"), prefix, feature, false);
                }
            }
            if ARM {
                add("ffr", "ffr", "sve", false);
            }
        }
        Language::Isa | Language::Simd | Language::Fp => {
            let raw = match (language, ARM) {
                (Language::Isa, true) => include_str!("../catalogs/arm64.tsv"),
                (Language::Isa, false) => include_str!("../catalogs/x86_64.tsv"),
                (Language::Fp, true) => include_str!("../catalogs/fp_arm64.tsv"),
                (Language::Fp, false) => include_str!("../catalogs/fp_x86_64.tsv"),
                (Language::Simd, true) => include_str!("../catalogs/simd_arm64.tsv"),
                (Language::Simd, false) => include_str!("../catalogs/simd_x86_64.tsv"),
                _ => unreachable!(),
            };
            for line in raw.lines().skip(1) {
                let f: Vec<_> = line.split('\t').collect();
                if f.len() != 3 {
                    return Err(format!("bad catalog row {line}").into());
                }
                add(f[0], f[1], f[2], false);
            }
        }
        Language::Reg if ARM => {
            for n in 0..=30 {
                for (prefix, group) in [("x", "gpr64"), ("w", "gpr32")] {
                    add(
                        &format!("{prefix}{n}"),
                        group,
                        "base",
                        cfg!(target_os = "macos") && n == 18,
                    );
                }
            }
            for (r, g) in [
                ("sp", "stack"),
                ("wsp", "stack"),
                ("xzr", "zero"),
                ("wzr", "zero"),
            ] {
                add(r, g, "base", false);
            }
        }
        Language::Reg => {
            for suffix in ["ax", "bx", "cx", "dx", "si", "di", "sp", "bp"] {
                for (prefix, group) in [("r", "gpr64"), ("e", "gpr32"), ("", "gpr16")] {
                    add(&format!("{prefix}{suffix}"), group, "base", false);
                }
            }
            for r in "al bl cl dl ah bh ch dh sil dil spl bpl".split_whitespace() {
                add(r, "gpr8", "base", false);
            }
            for n in 8..16 {
                for (suffix, g) in [("", "gpr64"), ("d", "gpr32"), ("w", "gpr16"), ("b", "gpr8")] {
                    add(&format!("r{n}{suffix}"), g, "base", false);
                }
            }
        }
    }
    Ok(entries)
}

impl Audit {
    pub fn new(language: Language) -> Result<Self> {
        let mut entries = catalog(language)?;
        let mut cases = BTreeMap::new();
        let arch = if ARM { "arm64" } else { "x86_64" };
        let prefix = format!("{}.{arch}.", language.id());
        for name in (0..).map_while(|i| language.name(i)) {
            let tail = name
                .strip_prefix(&prefix)
                .ok_or_else(|| format!("invalid case name {name}"))?;
            // Longest match makes b.cond distinct from b.
            let mut key = tail;
            let entry = loop {
                key = key
                    .rsplit_once('.')
                    .ok_or_else(|| format!("uncatalogued case {name}"))?
                    .0;
                if let Some(entry) = entries.get_mut(key) {
                    break entry;
                }
            };
            if entry.excluded || cases.insert(name, key.into()).is_some() {
                return Err(format!("invalid or duplicate case {name}").into());
            }
            entry.registered += 1;
        }
        Ok(Self {
            language,
            entries,
            cases,
            seen: HashSet::new(),
        })
    }
    pub fn group(&self, name: &str) -> Option<&str> {
        self.cases.get(name).map(|k| self.entries[k].group.as_str())
    }
    pub fn record(&mut self, name: &str, status: &str) -> Result<()> {
        let key = self
            .cases
            .get(name)
            .ok_or_else(|| format!("unknown case {name}"))?;
        if !self.seen.insert(name.into()) {
            return Err(format!("duplicate result {name}").into());
        }
        let entry = self.entries.get_mut(key).unwrap();
        match status {
            "PASS" => entry.pass += 1,
            "SKIP" => entry.skip += 1,
            "FAIL" | "CRASH" | "TIMEOUT" => entry.failures += 1,
            _ => return Err(format!("unknown status {status}").into()),
        }
        Ok(())
    }
    pub fn load(&mut self, path: &Path) -> Result<()> {
        let mut csv = csv::Reader::from_path(path)?;
        if !csv.headers()?.iter().eq([
            "language",
            "case",
            "status",
            "elapsed_us",
            "detail",
            "os",
            "arch",
        ]) {
            return Err("invalid CSV header".into());
        }
        for row in csv.records() {
            let row = row?;
            if &row[0] != self.language.id()
                || &row[5] != std::env::consts::OS
                || &row[6] != std::env::consts::ARCH
            {
                return Err("CSV language or native platform mismatch".into());
            }
            self.record(&row[1], &row[2])?;
        }
        if self.seen.is_empty() {
            return Err("empty results".into());
        }
        Ok(())
    }
    pub fn report(&self, detail: bool) -> u8 {
        let mut totals = BTreeMap::<&str, [usize; 7]>::new();
        for e in self.entries.values() {
            if e.excluded {
                continue;
            }
            for group in [e.group.as_str(), "TOTAL"] {
                let a = totals.entry(group).or_default();
                a[0] += 1;
                a[1] += usize::from(e.registered > 0);
                a[2] += usize::from(e.pass + e.failures > 0);
                a[3] += usize::from(e.status() == "PASS");
                a[4] += usize::from(e.status() == "UNSUPPORTED");
                a[5] += usize::from(e.failures > 0);
                a[6] += usize::from(e.status() == "PARTIAL");
            }
        }
        println!(
            "{} | {} {} | {} of {} case results",
            self.language.id(),
            std::env::consts::OS,
            std::env::consts::ARCH,
            self.seen.len(),
            self.cases.len()
        );
        println!(
            "{:<18} {:>5} {:>6} {:>6} {:>6} {:>6} {:>6} {:>7} {:>9}",
            "GROUP", "TOTAL", "IMPL", "RAN", "PASS", "SKIP", "FAIL", "PARTIAL", "PASS %"
        );
        let line = |g: &str, a: &[usize; 7]| {
            println!(
                "{g:<18} {:5} {:6} {:6} {:6} {:6} {:6} {:7} {:8.2}%",
                a[0],
                a[1],
                a[2],
                a[3],
                a[4],
                a[5],
                a[6],
                100. * a[3] as f64 / a[0] as f64
            )
        };
        for (g, a) in &totals {
            if *g != "TOTAL" {
                line(g, a);
            }
        }
        line("TOTAL", &totals["TOTAL"]);
        for feature in ["base", "extensions"] {
            let list: Vec<_> = self
                .entries
                .values()
                .filter(|e| !e.excluded && (e.feature == "base") == (feature == "base"))
                .collect();
            if !list.is_empty() {
                println!(
                    "{feature} | {} / {} implemented | {} fully passed",
                    list.iter().filter(|e| e.registered > 0).count(),
                    list.len(),
                    list.iter().filter(|e| e.status() == "PASS").count()
                );
            }
        }
        for (key, e) in &self.entries {
            if detail || e.status() != "PASS" {
                println!(
                    "{key:<18} {:<15} {:<16} pass={} skip={} failed={} registered={}",
                    e.feature,
                    e.status(),
                    e.pass,
                    e.skip,
                    e.failures,
                    e.registered
                );
            }
        }
        if totals["TOTAL"][5] > 0 {
            1
        } else if self.seen.len() != self.cases.len() || totals["TOTAL"][1] != totals["TOTAL"][0] {
            2
        } else {
            0
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn inventory_is_independent_and_complete() {
        for lang in [
            Language::Isa,
            Language::Reg,
            Language::Simd,
            Language::Fp,
            Language::Vreg,
        ] {
            let audit = Audit::new(lang).unwrap();
            let denominator = match (lang, ARM) {
                (Language::Isa, true) => 301,
                (Language::Isa, false) => 180,
                (Language::Reg, true) => 66,
                (Language::Reg, false) => 68,
                (Language::Vreg, true) => 241,
                (Language::Vreg, false) => 120,
                (Language::Simd, true) => 908,
                (Language::Simd, false) => 735,
                (Language::Fp, true) => 48,
                (Language::Fp, false) => 213,
                _ => unreachable!(),
            };
            assert_eq!(audit.entries.len(), denominator);
            for (name, e) in audit.entries {
                assert!(e.excluded || e.registered > 0, "missing {name}");
                assert_eq!(
                    e.status(),
                    if e.excluded {
                        "ABI_RESERVED"
                    } else {
                        "NOT_RUN"
                    }
                );
            }
        }
    }
    #[test]
    fn partial_or_skipped_does_not_count_as_pass() {
        let mut e = Entry::default();
        assert_eq!(e.status(), "UNIMPLEMENTED");
        e.registered = 2;
        e.pass = 1;
        assert_eq!(e.status(), "NOT_RUN");
        e.skip = 1;
        assert_eq!(e.status(), "PARTIAL");
        e.pass = 0;
        e.skip = 2;
        assert_eq!(e.status(), "UNSUPPORTED");
        e.skip = 1;
        e.failures = 1;
        assert_eq!(e.status(), "FAILED");
    }
    #[test]
    fn rejects_unknown_and_duplicate_results() {
        let mut audit = Audit::new(Language::Isa).unwrap();
        let name = Language::Isa.name(0).unwrap();
        audit.record(name, "PASS").unwrap();
        assert!(audit.record(name, "PASS").is_err());
        assert!(audit.record("unknown", "PASS").is_err());
    }
}
