// Raw encodings keep the baseline assembler target independent of the
// optional extensions. All of these reuse x9, x10 and x11 (or their W forms).
#define OPTIONAL(op, form, bits, feature, code, ...) \
 {"isa.arm64." #op "." #form,bits,ARM_RUN(code), \
 +[](const Input& v, U)->Result {return __VA_ARGS__;},Feature::feature},
OPTIONAL(cfinv,nzcv,64,flagm,".inst 0xd500401f", Result{v.d,v.flags^2})
OPTIONAL(rmif,x_ror5_mask11,64,flagm,".inst 0xba02852b", Result{v.d,(v.flags&4)|((v.a>>5)&11)})
OPTIONAL(setf8,w_reg,32,flagm,".inst 0x3a00092d", setf(v,8))
OPTIONAL(setf16,w_reg,32,flagm,".inst 0x3a00492d", setf(v,16))
OPTIONAL(axflag,nzcv,64,flagm2,".inst 0xd500405f", Result{v.d,(v.flags&1)?4U:(v.flags&6)})
OPTIONAL(xaflag,nzcv,64,flagm2,".inst 0xd500403f", Result{v.d,xaflag[(v.flags>>1)&3]})
OPTIONAL(bc.cond,eq,64,hbc,"mov x11,#1\n\t.inst 0x54000050\n\tmov x11,#0",v.keep(v.cond(0)))
#define CSSC(op,w,x,expr) \
 OPTIONAL(op,w_reg,32,cssc,".inst " #w,v.keep(expr)) \
 OPTIONAL(op,x_reg,64,cssc,".inst " #x,v.keep(expr))
CSSC(abs, 0x5ac0212b,0xdac0212b,(v.a&v.sign)?-v.a:v.a)
CSSC(cnt, 0x5ac01d2b,0xdac01d2b,pop(v.a))
CSSC(ctz, 0x5ac0192b,0xdac0192b,pop(((v.a&-v.a)-1)&v.mask))
CSSC(smax,0x1aca612b,0x9aca612b,(v.a^v.sign)>(v.b^v.sign)?v.a:v.b)
CSSC(smin,0x1aca692b,0x9aca692b,(v.a^v.sign)<(v.b^v.sign)?v.a:v.b)
CSSC(umax,0x1aca652b,0x9aca652b,v.a>v.b?v.a:v.b)
CSSC(umin,0x1aca6d2b,0x9aca6d2b,v.a<v.b?v.a:v.b)
#undef CSSC
#undef OPTIONAL
