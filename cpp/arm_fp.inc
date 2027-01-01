#ifdef __linux__
#define FP_CAP ((getauxval(AT_HWCAP)&HWCAP_FP)!=0)
#else
#define FP_CAP true
#endif
#define FP_CASE(op,mode,cond,index) \
 EXT(cpu.arm64.fp.op.f64.mode.cond,FP_CAP,([](){return arm_fp::verify(arm_fp::Op::op,arm_fp::Mode::mode,index);})),
#define FP_MODE(op,mode) \
 FP_CASE(op,mode,positive_zero,0) \
 FP_CASE(op,mode,negative_zero,1) \
 FP_CASE(op,mode,positive_half,2) \
 FP_CASE(op,mode,negative_half,3) \
 FP_CASE(op,mode,positive_odd_half,4) \
 FP_CASE(op,mode,negative_odd_half,5) \
 FP_CASE(op,mode,positive_even_half,6) \
 FP_CASE(op,mode,negative_even_half,7) \
 FP_CASE(op,mode,positive_subnormal,8) \
 FP_CASE(op,mode,negative_subnormal,9) \
 FP_CASE(op,mode,positive_inf,10) \
 FP_CASE(op,mode,negative_inf,11) \
 FP_CASE(op,mode,quiet_nan,12) \
 FP_CASE(op,mode,signaling_nan,13) \
 FP_CASE(op,mode,i32_max,14) \
 FP_CASE(op,mode,i32_max_plus_half,15) \
 FP_CASE(op,mode,i32_upper_exclusive,16) \
 FP_CASE(op,mode,i32_min,17) \
 FP_CASE(op,mode,i32_below_min,18) \
 FP_CASE(op,mode,u32_max,19) \
 FP_CASE(op,mode,u32_upper_exclusive,20) \
 FP_CASE(op,mode,i64_last_in_range,21) \
 FP_CASE(op,mode,i64_upper_exclusive,22) \
 FP_CASE(op,mode,i64_min,23) \
 FP_CASE(op,mode,i64_below_min,24) \
 FP_CASE(op,mode,u64_last_in_range,25) \
 FP_CASE(op,mode,u64_upper_exclusive,26) \
 FP_CASE(op,mode,positive_quarter,27) \
 FP_CASE(op,mode,negative_three_quarters,28) \
 FP_CASE(op,mode,exact_three,29)
#define FP_MATRIX(op) FP_MODE(op,nearest) FP_MODE(op,plus) FP_MODE(op,minus) FP_MODE(op,zero)
FP_MATRIX(frinti)
FP_MATRIX(frintx)
FP_MATRIX(fcvtzs32)
FP_MATRIX(fcvtzs64)
FP_MATRIX(fcvtzu32)
FP_MATRIX(fcvtzu64)
FP_MATRIX(fcvtas32)
FP_MATRIX(fcvtas64)
EXT(cpu.arm64.fp.fpsr.accumulate.ixc_ioc,FP_CAP,([](){return arm_fp::sticky(false,false);})),
EXT(cpu.arm64.fp.fpsr.accumulate.ioc_ixc,FP_CAP,([](){return arm_fp::sticky(true,false);})),
EXT(cpu.arm64.fp.fpsr.clear.ixc_ioc,FP_CAP,([](){return arm_fp::sticky(false,true);})),
EXT(cpu.arm64.fp.fpsr.clear.ioc_ixc,FP_CAP,([](){return arm_fp::sticky(true,true);})),
EXT(cpu.arm64.fp.restore.forward,FP_CAP,([](){return arm_fp::order(false);})),
EXT(cpu.arm64.fp.restore.reverse,FP_CAP,([](){return arm_fp::order(true);})),
#undef FP_MATRIX
#undef FP_MODE
#undef FP_CASE
#undef FP_CAP
