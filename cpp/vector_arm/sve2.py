"""Build the SVE2 oracle table. No target machine or emulator required."""
from pathlib import Path
import struct
import subprocess
import tempfile

forms={}
cases=[]
def word(value,bits):
    return sum((value % (1<<bits))<<i for i in range(0,64,bits))

def pair(a,b,bits=8):
    return word((a%(1<<bits)) | ((b%(1<<bits))<<bits),bits*2)

def emit(asm,form,d,a,b,expected,cap='sve2',label='normal'):
    index=forms.setdefault(asm,len(forms))
    cases.append((f'simd.arm64.sve.{asm.split()[0]}.{form}.{label}',index,cap,d,a,b,expected))

for t,sel in enumerate('bt'):
    a,b=[3,7][t],[5,2][t]
    for s in ('u','s'):
        for name,r in [('addl',a+b),('subl',a-b),('abdl',abs(a-b)),('abal',23+abs(a-b)),
                       ('mull',a*b),('mlal',23+a*b),('mlsl',23-a*b)]:
            emit(f'{s}{name}{sel} z0.h,z1.b,z2.b','u8_to_u16',word(23,16),pair(3,7),pair(5,2),word(r,16))
        for name,r in [('addw',23+b),('subw',23-b)]:
            emit(f'{s}{name}{sel} z0.h,z1.h,z2.b','u8_to_u16',0,word(23,16),pair(5,2),word(r,16))
        emit(f'{s}shll{sel} z0.h,z1.b,#2','u8_to_u16',0,pair(3,7),0,word(a*4,16))
    for name,result in [('sqdmull',2*a*b),('sqdmlal',47+2*a*b),('sqdmlsl',47-2*a*b)]:
        emit(f'{name}{sel} z0.s,z1.h,z2.h','s16_to_s32',word(47,32),pair(3,7,16),pair(5,2,16),word(result,32))
    def narrow(asm,x,y,result,label='normal'):
        emit(asm,'u16_to_u8',pair(17,41),word(x,16),word(y,16),
             pair(17,result) if t else pair(result,0),label=label)
    for name,op in [('addhn',1),('subhn',-1)]:
        for rnd in ('','r'):
            x,y=0x13a1,0x0210
            narrow(f'{rnd}{name}{sel} z0.b,z1.h,z2.h',x,y,(x+op*y+(128 if rnd else 0))>>8)
    for name in ['sqxtn','uqxtn','sqxtun']:
        narrow(f'{name}{sel} z0.b,z1.h',300,0,127 if name=='sqxtn' else 255,'saturate')
    for name in ['shrn','rshrn','sqshrn','sqrshrn','uqshrn','uqrshrn','sqshrun','sqrshrun']:
        narrow(f'{name}{sel} z0.b,z1.h,#2',11,0,3 if 'rsh' in name else 2)
    for name,res,carry in [('adcl',11+a+1,0),('sbcl',11-a,1)]:
        emit(f'{name}{sel} z0.s,z1.s,z2.s','u32',pair(11,2,32),pair(3,7,32),pair(0,1,32),pair(res,carry,32))
    emit(f'eor{sel}{"bt"[1-t]} z0.b,z1.b,z2.b','u8',pair(11,17),pair(3,7),pair(5,2),pair(11,7^5) if t else pair(3^2,17))

for op,r in [('saddlbt',5),('ssublbt',1),('ssubltb',2)]:
    emit(f'{op} z0.h,z1.b,z2.b','s8_to_s16',0,pair(3,7),pair(5,2),word(r,16))
for op,r in [('sqdmlalbt',59),('sqdmlslbt',35)]:
    emit(f'{op} z0.s,z1.h,z2.h','s16_to_s32',word(47,32),pair(3,7,16),pair(5,2,16),word(r,32))
for s in 'su':
    emit(f'{s}adalp z0.h,p0/m,z1.b','u8_to_u16',word(13,16),pair(3,7),0,word(23,16))
    emit(f'{s}aba z0.b,z1.b,z2.b','u8',word(13,8),word(2,8),word(5,8),word(16,8))
    for name,x,y,r in [('qadd',127 if s=='s' else 255,1,127 if s=='s' else 255),
                       ('qsub',9,2,7),('qsubr',2,9,7),('hadd',9,2,5),('rhadd',9,2,6),
                       ('hsub',9,2,3),('hsubr',2,9,3),
                       ('qshl',9,2,36),('qshlr',2,9,36),('qrshl',9,2,36),('qrshlr',2,9,36),
                       ('rshl',9,2,36),('rshlr',2,9,36)]:
        emit(f'{s}{name} z0.b,p0/m,z0.b,z1.b','u8',word(x,8),word(y,8),0,word(r,8))
    emit(f'{s}rshr z0.b,p0/m,z0.b,#2','u8',word(11,8),0,0,word(3,8))
    for op,r in [('sra',7),('rsra',8)]:
        emit(f'{s}{op} z0.b,z1.b,#2','u8',word(5,8),word(11,8),0,word(r,8))
    for name,r in [('maxp',pair(9,7)),('minp',pair(2,3))]:
        emit(f'{s}{name} z0.b,p0/m,z0.b,z1.b','u8',pair(9,2),pair(3,7),0,r)
for op in ['sqneg','sqabs']:
    emit(f'{op} z0.b,p0/m,z1.b','s8',0,word(-128,8),0,word(127,8),label='saturate')
for op in ['suqadd','usqadd']:
    emit(f'{op} z0.b,p0/m,z0.b,z1.b','u8',word(5,8),word(9,8),0,word(14,8))
emit('sqshlu z0.b,p0/m,z0.b,#2','s8',word(-3,8),0,0,0,label='negative')
emit('addp z0.b,p0/m,z0.b,z1.b','u8',pair(9,2),pair(3,7),0,pair(11,10))
emit('sli z0.b,z1.b,#2','u8',word(1,8),word(9,8),0,word(37,8))
emit('sri z0.b,z1.b,#2','u8',word(0xc0,8),word(9,8),0,word(0xc2,8))
for op,r in [('sqdmulh',2),('sqrdmulh',2)]:
    emit(f'{op} z0.h,z1.h,z2.h','s16',0,word(16384,16),word(4,16),word(r,16))
for op,r in [('sqrdmlah',7),('sqrdmlsh',3)]:
    emit(f'{op} z0.h,z1.h,z2.h','s16',word(5,16),word(16384,16),word(4,16),word(r,16))
for op in ['cadd','sqcadd']:
    emit(f'{op} z0.h,z0.h,z1.h,#90','s16',pair(9,2,16),pair(3,7,16),0,pair(2,5,16))
emit('cmla z0.h,z1.h,z2.h,#0','s16',word(1,16),pair(3,7,16),pair(5,2,16),pair(16,7,16))
emit('sqrdcmlah z0.h,z1.h,z2.h,#0','s16',word(1,16),word(16384,16),word(4,16),word(3,16))
emit('cdot z0.s,z1.b,z2.b,#0','s8',word(1,32),pair(2,1),pair(3,2),word(1+2*(2*3-1*2),32))
for op,r in [('bsl',0xad),('bsl1n',0x5d),('bsl2n',0xa2),('nbsl',0x52)]:
    emit(f'{op} z0.d,z0.d,z1.d,z2.d','u64',word(0xab,8),word(0xcd,8),word(0xf0,8),word(r,8))
emit('histcnt z0.s,p0/z,z1.s,z2.s','u32',word(1,32),word(5,32),word(7,32),0,label='distinct')
emit('histseg z0.b,z1.b,z2.b','u8',0,word(3,8),word(3,8),word(16,8))
emit('pmul z0.b,z1.b,z2.b','u8',0,word(3,8),word(3,8),word(5,8))
emit('tbx z0.b,z1.b,z2.b','u8',0,word(7,8),word(3,8),word(7,8))
for op,r in [('bdep',5),('bext',1),('bgrp',17)]:
    emit(f'{op} z0.b,z1.b,z2.b','u8',0,word(3,8),word(0x55,8),word(r,8),'perm')
for op in ['usdot','sudot']:
    rhs='z2.b' if op=='usdot' else 'z2.b[0]'
    emit(f'{op} z0.s,z1.b,{rhs}','s32',word(1,32),word(3,8),word(4,8),word(49,32),'i8mm')

setup=['ptrue p0.b','dup z0.d,x0','dup z1.d,x1','dup z2.d,x2']
finish=['st1b {z0.b},p0,[x3]','cntb x0','ret']
src='.text\n'+'\n'.join(setup+list(forms)+finish)+'\n'
with tempfile.TemporaryDirectory() as tmp:
    obj=Path(tmp)/'sve.o'
    subprocess.run(['clang','-target','aarch64-linux-gnu','-march=armv9-a+sve2-bitperm+i8mm','-x','assembler','-c','-o',str(obj),'-'],input=src,text=True,check=True)
    elf=obj.read_bytes()
    section=struct.unpack_from('<Q',elf,40)[0]
    sections=[struct.unpack_from('<IIQQQQIIQQ',elf,section+64*i)
              for i in range(struct.unpack_from('<H',elf,60)[0])]
    code,=[s for s in sections if s[1]==1 and s[2]&4]
    words=struct.unpack_from('<'+'I'*(len(setup)+len(forms)+len(finish)),elf,code[4])

def sequence(items):
    return ''.join(f'.inst 0x{x:08x}\\n' for x in items)
lines=['// Generated by cpp/vector_arm/sve2.py.',
       '#define IC_LOAD "'+sequence(words[:len(setup)])+'"',
       '#define IC_STORE "'+sequence(words[-len(finish):])+'"']
for asm,i in forms.items():
    lines.append(f'IC_DEFINE({i}, 0x{words[i+len(setup)]:08x}) // {asm}')
lines.append('static constexpr Test tests[] = {')
for ident,index,cap,*values in cases:
    lines.append('  {"'+ident+'",IC_NAME('+str(index)+'),Feature::'+cap+','+','.join(f'0x{x:x}ULL' for x in values)+'},')
lines.append('};')
Path(__file__).with_name('sve2.inc').write_text('\n'.join(lines)+'\n')
print(len(forms),'SVE2 forms',len(cases),'cases')
