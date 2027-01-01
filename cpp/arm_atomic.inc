#define IC_EXCL(label, op) \
  RUN(cpu.arm64.atomic.label.single, arm_atomic::single<arm_atomic::Op::op>), \
  RUN(cpu.arm64.atomic.label.contended, arm_atomic::contended<arm_atomic::Op::op>),
IC_EXCL(ldxr_stxr, exclusive)
IC_EXCL(ldaxr_stlxr, acquire_release)
#undef IC_EXCL
#define IC_LSE(label, fn) EXT(cpu.arm64.atomic.label, ARM_CAP(LSE, ATOMICS), fn),
IC_LSE(ldadd.single, arm_atomic::single<arm_atomic::Op::ldadd>)
IC_LSE(ldadd.contended, arm_atomic::contended<arm_atomic::Op::ldadd>)
IC_LSE(cas.match, []{return arm_atomic::compare_exchange(arm_atomic::Op::cas,true);})
IC_LSE(cas.mismatch, []{return arm_atomic::compare_exchange(arm_atomic::Op::cas,false);})
IC_LSE(cas.contended, arm_atomic::contended<arm_atomic::Op::cas>)
IC_LSE(casp.match, []{return arm_atomic::compare_exchange(arm_atomic::Op::casp,true);})
IC_LSE(casp.mismatch_low, []{return arm_atomic::compare_exchange(arm_atomic::Op::casp,false);})
IC_LSE(casp.mismatch_high, []{return arm_atomic::compare_exchange(arm_atomic::Op::casp,false,true);})
IC_LSE(casp.contended, arm_atomic::contended<arm_atomic::Op::casp>)
#undef IC_LSE
