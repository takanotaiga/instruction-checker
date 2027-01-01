#define IC_SEL(op, cc, num, other) \
 ARM_CASE(op,w_##cc,32,#op " w11,w9,w10," #cc,v.keep(v.cond(num)?v.a:(other))) \
 ARM_CASE(op,x_##cc,64,#op " x11,x9,x10," #cc,v.keep(v.cond(num)?v.a:(other)))
#define IC_COMPARE(op,cc,n,sub) \
 ARM_CASE(op,w_reg_##cc,32,#op " w9,w10,#5," #cc,Result{v.d,v.cond(n)?v.arithmetic(v.b,sub,false,true).flags:5}) \
 ARM_CASE(op,x_reg_##cc,64,#op " x9,x10,#5," #cc,Result{v.d,v.cond(n)?v.arithmetic(v.b,sub,false,true).flags:5}) \
 ARM_CASE(op,w_imm_##cc,32,#op " w9,#17,#5," #cc,Result{v.d,v.cond(n)?v.arithmetic(17,sub,false,true).flags:5}) \
 ARM_CASE(op,x_imm_##cc,64,#op " x9,#17,#5," #cc,Result{v.d,v.cond(n)?v.arithmetic(17,sub,false,true).flags:5})
#define IC_TAKEN(code) "mov x11,#1\n\t" code " 1f\n\tmov x11,#0\n1:"
#define IC_CONDITION(cc,n) \
 IC_SEL(csel,cc,n,v.b) \
 IC_SEL(csinc,cc,n,v.b+1) \
 IC_SEL(csinv,cc,n,~v.b) \
 IC_SEL(csneg,cc,n,-v.b) \
 IC_COMPARE(ccmp,cc,n,true) \
 IC_COMPARE(ccmn,cc,n,false) \
 ARM_CASE(b.cond,cc,64,IC_TAKEN("b." #cc),v.keep(v.cond(n)))
IC_CONDITION(eq,0)
IC_CONDITION(ne,1)
IC_CONDITION(cs,2)
IC_CONDITION(cc,3)
IC_CONDITION(mi,4)
IC_CONDITION(pl,5)
IC_CONDITION(vs,6)
IC_CONDITION(vc,7)
IC_CONDITION(hi,8)
IC_CONDITION(ls,9)
IC_CONDITION(ge,10)
IC_CONDITION(lt,11)
IC_CONDITION(gt,12)
IC_CONDITION(le,13)
IC_CONDITION(al,14)
IC_CONDITION(nv,15)
ARM_CASE(b,imm,64,IC_TAKEN("b"),v.keep(1))
ARM_CASE(br,x_target,64,"adr x9,1f\n\tmov x11,#1\n\tbr x9\n\tmov x11,#0\n1: hint #38",v.keep(1))
ARM_CASE(ret,x_target,64,"adr x9,1f\n\tmov x11,#1\n\tret x9\n\tmov x11,#0\n1:",v.keep(1))
#define IC_LINK(code) "adr x9,1f\n\tadr x10,2f\n\t" code "\n1: mov x11,#1\n\tb 3f\n2: hint #38\n\tsub x11,x30,x9\n3:"
ARM_CASE(bl,imm,64,IC_LINK("bl 2f"),v.keep(0))
ARM_CASE(blr,x_target,64,IC_LINK("blr x10"),v.keep(0))
ARM_CASE(cbz,w_reg,32,IC_TAKEN("cbz w9,"),v.keep(v.a==0))
ARM_CASE(cbz,x_reg,64,IC_TAKEN("cbz x9,"),v.keep(v.a==0))
ARM_CASE(cbnz,w_reg,32,IC_TAKEN("cbnz w9,"),v.keep(v.a!=0))
ARM_CASE(cbnz,x_reg,64,IC_TAKEN("cbnz x9,"),v.keep(v.a!=0))
ARM_CASE(tbz,w_bit31,32,IC_TAKEN("tbz w9,#31,"),v.keep(!(v.a&v.sign)))
ARM_CASE(tbz,x_bit63,64,IC_TAKEN("tbz x9,#63,"),v.keep(!(v.a&v.sign)))
ARM_CASE(tbnz,w_bit31,32,IC_TAKEN("tbnz w9,#31,"),v.keep((v.a&v.sign)!=0))
ARM_CASE(tbnz,x_bit63,64,IC_TAKEN("tbnz x9,#63,"),v.keep((v.a&v.sign)!=0))
ARM_CASE(adr,forward,64,"adr x12,1f\n1: adr x11,2f\n2:",v.keep(base+4))
ARM_CASE(adr,backward,64,"1: adr x12,1b\n\tadr x11,1b",v.keep(base))
// ADRP X11, current page. Encoding has a zero page delta and needs no relocation.
ARM_CASE(adrp,current_page,64,"adr x12,1f\n1: .inst 0x9000000b",v.keep(base&~U{4095}))
ARM_CASE(nop,preserve,64,"nop",v.keep(v.d))
ARM_CASE(yield,preserve,64,"yield",v.keep(v.d))
ARM_CASE(prfm,sp,64,"prfm pldl1keep,[sp]",v.keep(v.d))
ARM_CASE(prfum,sp,64,"prfum pldl1keep,[sp,#1]",v.keep(v.d))
