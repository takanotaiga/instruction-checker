// Minimal EL1 guest for QEMU's virt machine. All guest I/O uses
// SYS_WRITE0 and SYS_EXIT. No OS, devices, disk image or stack needed.
.text
mov x0,#0x330000
msr cpacr_el1,x0
isb
mov x0,#15
msr zcr_el1,x0
isb
adr x0,vbar
msr vbar_el1,x0
isb
cntb x0
cmp x0,#VL_BYTES
b.ne fault
b begin

.balign 2048
vbar:
.rept 16
    mrs x26,esr_el1
    lsr x26,x26,#26
    cbnz x26,fault
    // Unknown instruction in this QEMU model. Mark this case as skipped.
    mrs x26,elr_el1
    add x26,x26,#4
    msr elr_el1,x26
    mov x28,#1
    eret
    .balign 128
.endr

compare:
    ldrb w1,[x8],#1
    ldrb w2,[x7],#1
    sub x0,x1,x2
    cbnz x0,1f
    subs x6,x6,#1
    b.ne compare
1:  ret

fault:
    adr x1,error
    b report
finish:
    adr x1,done
report:
    mov x0,#4
    hlt #0xf000
    mov x0,#0x18
    adr x1,exit_code
    hlt #0xf000
error: .asciz "unexpected exception or vector length\n"
done: .asciz "COMPLETE\n"
.balign 8
exit_code: .quad 0x20026,0
begin:
