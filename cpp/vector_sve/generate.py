"""Build instruction words with clang's AArch64 assembler. No runtime assembler."""
import re,struct,subprocess
from pathlib import Path
out=Path(__file__).parent
cases={}
def check(op,insn,expected,init='',post='',gate='sve',kind='words'):
    assert op not in cases,op
    seq=';'.join(s.strip() for s in (init,insn,post) if s.strip())
    cases[op]=(seq,expected,gate,kind)
def pred(op,insn,want,init='',gate='sve'):
    check(op,insn,'0xffffffff' if want else 0,init,'mov z0.s,p3/z,#-1',gate)
# Standard initial state z0=8 z1=2 z2=3, word predicate p0 is all-active.
for op,expect in dict(add=5,sub=-1,and_=2,orr=3,eor=1,bic=0).items():
    op=op.rstrip('_')
    ty='d' if op not in ['add','sub'] else 's'
    check(op,f'{op} z0.{ty},z1.{ty},z2.{ty}',expect)
for op,expect in dict(subr=-6,mul=16,sdiv=4,udiv=4,sdivr=0,udivr=0,smulh=0,umulh=0,smax=8,umax=8,smin=2,umin=2,sabd=6,uabd=6,lsl=32,lsr=2,asr=2,asrr=0,lslr=512,lsrr=0).items():
    check(op,f'{op} z0.s,p0/m,z0.s,z1.s',expect)
for op,expect in dict(abs=2,neg=-2,cls=29,clz=30,cnt=1,cnot=0,not_=0xfffffffd,rbit=0x40000000,revb=0x02000000,revh=0x20000,sxtb=-1,sxth=-1,uxtb=255,uxth=65535).items():
    op=op.rstrip('_')
    check(op,f'{op} z0.s,p0/m,z1.s',expect,'mov z1.s,#-1' if 'xt' in op else '')
for op,want in [('sxtw','~0ULL'),('uxtw','0xffffffffULL'),('revw','0x200000000ULL')]:
    check(op,f'{op} z0.d,p0/m,z1.d',want,'ptrue p0.d;mov z1.d,#'+('2' if op=='revw' else '-1'),kind='dwords')
for op,want in [('mla',14),('mls',2),('mad',19),('msb',-13)]:
    check(op,f'{op} z0.s,p0/m,z1.s,z2.s',want)
for op in ['sdot','udot']:
    check(op,f'{op} z0.s,z1.b,z2.b',32,'mov z1.b,#2;mov z2.b,#3')
check('asrd','asrd z0.s,p0/m,z0.s,#1',-3,'mov z0.s,#-7')
check('adr','adr z0.s,[z1.s,z2.s,lsl #2]',14)
check('index','index z0.s,#3,#2','3+2*i')
check('dup','dup z0.s,#11',11)
check('dupm','dupm z0.s,#0xff00ff00','0xff00ff00')
check('cpy','cpy z0.s,p0/m,#13',13)
check('sel','sel z0.s,p0,z1.s,z2.s',2)
check('compact','compact z0.s,p0,z1.s',2)
check('movprfx','movprfx z0,z1',5,post='add z0.s,p0/m,z0.s,z2.s')
check('insr','insr z0.s,w10','i==0?7:8','mov w10,#7')
check('splice','splice z0.s,p0,z0.s,z2.s',8)
check('rev','rev z0.s,z1.s','vl/4-1-i','index z1.s,#0,#1')
check('ext','ext z0.b,z0.b,z1.b,#4','i+1==vl/4?2:8')
check('tbl','tbl z0.b,{z1.b},z2.b',0x02020202,'mov z2.b,#0')
for op in 'sunpkhi sunpklo uunpkhi uunpklo'.split():
    check(op,f'{op} z0.s,z1.h',-2 if op[0]=='s' else 65534,'mov z1.h,#-2')
for op in 'zip1 zip2 uzp1 uzp2 trn1 trn2'.split():
    check(op,f'{op} z0.s,z1.s,z2.s','i<vl/8?2:3' if op.startswith('uzp') else '2+(i&1)')
for op,want in dict(saddv='vl/2',uaddv='vl/2',smaxv=2,sminv=2,umaxv=2,uminv=2,andv=2,orv=2,eorv=0).items():
    reg='d0' if op.endswith('addv') else 's0'
    check(op,f'{op} {reg},p0,z1.s',want,kind='low')
for op in ['clasta','clastb','lasta','lastb']:
    check(op,f'{op} w10,p0,'+('w10,' if op[0]=='c' else '')+'z1.s',2,'mov w10,#9','dup z0.s,w10')
for op,want in dict(cmpeq=False,cmpne=True,cmpge=False,cmpgt=False,cmphi=False,cmphs=False,cmple=True,cmplt=True,cmplo=True,cmpls=True).items():
    pred(op,f'{op} p3.s,p0/z,z1.s,z2.s',want)
for op in 'whilege whilegt whilehi whilehs whilele whilelo whilels whilelt'.split():
    descending=op in ['whilege','whilegt','whilehi','whilehs']
    pred(op,f'{op} p3.s,x10,x11',True,('mov x10,#512;mov x11,#3' if descending else 'mov x10,#3;mov x11,#512'),'sve2' if descending else 'sve')
for op in 'ands bics eors nand nands nor nors orn orns orrs'.split():
    pred(op,f'{op} p3.b,p0/z,p0.b,p1.b',op not in ['ands','nor','nors'],'pfalse p1.b')
for op in ['brka','brkas','brkb','brkbs']:
    pred(op,f'{op} p3.b,p0/z,p1.b',True,'pfalse p1.b')
for op in ['brkn','brkns']:
    pred(op,f'{op} p3.b,p0/z,p1.b,p3.b',True,'ptrue p1.s;ptrue p3.s')
for op in ['brkpa','brkpas','brkpb','brkpbs']:
    pred(op,f'{op} p3.b,p0/z,p1.b,p2.b',True,'ptrue p1.s;pfalse p2.b')
for op in ['ptrue','ptrues']:
    pred(op,op+' p3.s',True)
pred('pfalse','pfalse p3.b',False)
for op in ['pfirst','pnext']:
    check(op,f'{op} p3.{"b" if op=="pfirst" else "s"},p0,p3.{"b" if op=="pfirst" else "s"}','i==0?1:0','pfalse p3.b','mov z0.s,p3/z,#1')
for op in ['punpkhi','punpklo']:
    pred(op,op+' p3.h,p1.b',True,'ptrue p1.b')
check('ptest','ptest p0,p0.b',1,'','cset w10,ne;dup z0.s,w10')
for op in ['ctermne','ctermeq']:
    check(op,f'{op} w10,w11',1,'mov w10,#5;mov w11,#5;cmp w10,w11','cset w10,eq;dup z0.s,w10')
for op in ['setffr','wrffr','rdffr','rdffrs']:
    init='ptrue p1.b;setffr'
    insn=dict(setffr='setffr',wrffr='wrffr p1.b',rdffr='rdffr p3.b',rdffrs='rdffrs p3.b,p0/z')[op]
    post=('' if op.startswith('rd') else 'rdffr p3.b;')+'mov z0.s,p3/z,#1'
    check(op,insn,1,init,post)
for op,expect in [('addvl','7+vl'),('addpl','7+vl/8'),('rdvl','vl')]:
    check(op,f'{op} x10,'+('x10,' if op!='rdvl' else '')+'#1',expect,'mov x10,#7','dup z0.s,w10')
for suffix,scale in zip('bhsd',[1,2,4,8]):
    for prefix in 'cnt inc dec sqinc uqinc sqdec uqdec'.split():
        op=prefix+('w' if suffix=='s' else suffix)
        exp=('' if prefix=='cnt' else '512+' if 'inc' in prefix else '512-')+f'vl/{scale}'
        check(op,f'{op} x10',exp,'mov x10,#512','dup z0.s,w10')
for op in ['cntp','incp','decp','sqincp','sqdecp','uqincp','uqdecp']:
    expr='vl/4' if op=='cntp' else '512+vl/4' if 'inc' in op else '512-vl/4'
    check(op,f'{op} x10,'+('p0,' if op=='cntp' else '')+'p0.s',expr,'mov x10,#512','dup z0.s,w10')
def bits(v):
    return int.from_bytes(struct.pack('<f',v),'little')
def real(op,args,value,init='',gate='sve',kind='words'):
    check(op,op+' '+args,hex(bits(value)) if isinstance(value,(int,float)) else value,init,gate=gate,kind=kind)
f='fdup z0.s,#8.0;fdup z1.s,#2.0;fdup z2.s,#3.0'
for op,v in dict(fabd=6,fadd=10,fdiv=4,fdivr=0.25,fmax=8,fmaxnm=8,fmin=2,fminnm=2,fmul=16,fmulx=16,fsub=6,fsubr=-6).items():
    real(op,'z0.s,p0/m,z0.s,z1.s',v,f)
for op,v in dict(fmaxnmp=2,fmaxp=2,fminp=2,fminnmp=2,faddp=4).items():
    real(op,'z0.s,p0/m,z0.s,z1.s',v,'fdup z0.s,#2.0;fdup z1.s,#2.0','sve2')
for op,v in dict(fmaxnmv=2,fmaxv=2,fminnmv=2,fminv=2,faddv='float_bits(float(vl/2))').items():
    real(op,'s0,p0,z1.s',v,f,kind='scalar')
real('fadda','s0,p0,s0,z1.s','float_bits(float(8+vl/2))',f,kind='scalar')
for op,v in dict(fmla=14,fmls=2,fmad=19,fmsb=-13,fnmad=-19,fnmsb=13,fnmla=-14,fnmls=-2).items():
    real(op,'z0.s,p0/m,z1.s,z2.s',v,f)
for op,w in dict(facge=False,facgt=False,fcmeq=False,fcmge=False,fcmgt=False,fcmne=True,fcmuo=False).items():
    pred(op,f'{op} p3.s,p0/z,z1.s,z2.s',w,f)
for op in ['fcmle','fcmlt']:
    pred(op,op+' p3.s,p0/z,z1.s,#0.0',True,'fdup z1.s,#-2.0')
real('fcadd','z0.s,p0/m,z0.s,z1.s,#90','float_bits((i&1)?10.f:6.f)',f)
real('fcmla','z0.s,p0/m,z1.s,z2.s,#0',14,f)
real('fcpy','z0.s,p0/m,#2.0',2)
real('fdup','z0.s,#3.0',3)
real('fcvt','z0.s,p0/m,z1.d','(i&1)?0:float_bits(2.f)','ptrue p0.d;fdup z1.d,#2.0')
for op in ['fcvtzs','fcvtzu']:
    check(op,op+' z0.s,p0/m,z1.s',2,'fdup z1.s,#2.5')
for op in ['scvtf','ucvtf']:
    real(op,'z0.s,p0/m,z1.s',2)
for op,v in dict(frinta=3,frinti=2,frintm=2,frintn=2,frintp=3,frintx=2,frintz=2).items():
    real(op,'z0.s,p0/m,z1.s',v,'fdup z1.s,#2.5')
real('fneg','z0.s,p0/m,z1.s',-2,f)
real('fabs','z0.s,p0/m,z1.s',2,'fdup z1.s,#-2.0')
real('fsqrt','z0.s,p0/m,z1.s',2,'fdup z1.s,#4.0')
real('fscale','z0.s,p0/m,z0.s,z1.s',4,'fdup z0.s,#8.0;mov z1.s,#-1')
real('frecps','z0.s,z1.s,z2.s',-4,f)
real('frsqrts','z0.s,z1.s,z2.s',-1.5,f)
real('frecpx','z0.s,p0/m,z1.s',1,f)
for op in ['frecpe','frsqrte']:
    real(op,'z0.s,z1.s',float('inf'),'mov z1.s,#0')
for op in ['urecpe','ursqrte']:
    check(op,op+' z0.s,p0/m,z1.s',0xffffffff,'mov z1.s,#0',gate='sve2')
real('fexpa','z0.s,z1.s',1,'mov w10,#8128;dup z1.s,w10')
real('ftsmul','z0.s,z1.s,z2.s',4,'fdup z1.s,#2.0;mov z2.s,#0')
real('ftssel','z0.s,z1.s,z2.s',2,'fdup z1.s,#2.0;mov z2.s,#0')
real('ftmad','z0.s,z0.s,z1.s,#0',1,'mov z0.s,#0;mov z1.s,#0')
for op in ['match','nmatch']:
    pred(op,op+' p3.b,p0/z,z1.b,z2.b',op=='match','mov z1.b,#5;mov z2.b,#5','sve2')
for op in ['whilerw','whilewr']:
    pred(op,op+' p3.s,x10,x11',True,'mov x10,#0;mov x11,#4096','sve2')
check('revd','revd z0.q,p0/m,z1.q',2,gate='sve2p1')
check('pmlal','pmlal {z0.q,z1.q},z2.d,z3.d','i%4==0?6:0','mov z0.s,#0;mov z1.s,#0;mov z2.d,#2;mov z3.d,#3',gate='sve_aes2')

def emit():
    source=''; lengths={}
    for op,(seq,want,gate,kind) in cases.items():
        seq='ptrue p0.s;mov z0.s,#8;mov z1.s,#2;mov z2.s,#3;'+seq+';str z0,[x9]'
        source+=seq.replace(';','\n')+'\n'
        lengths[op]=seq.count(';')+1
    cmd=['clang','-cc1as','-triple','aarch64-linux-gnu','-filetype','asm','-show-encoding','-o','-','-']
    for f in ['sve','sve2','sve2p1','sve2p2','sve2p3','sve-b16b16','sve-bfscale','sve2-bitperm','i8mm','bf16','faminmax','lut','cpa','sve-aes2','sve2-aes']:
        cmd+=['-target-feature','+'+f]
    result=subprocess.run(cmd,input=source,text=True,capture_output=True)
    if result.returncode:print(result.stderr);exit(1)
    words=iter(re.findall(r'encoding: \[([^\]]+)\]',result.stdout))
    code=['// Generated by generate.py. Do not edit instruction words manually.']
    for op,(seq,want,gate,kind) in cases.items():
        words32=[int.from_bytes(bytes(int(x,16) for x in next(words).split(',')),'little') for _ in range(lengths[op])]
        asm=''.join(f'.inst 0x{w:08x}\\n' for w in words32)
        code.append(f'// {seq}\nSVE_TEST({op},{kind},{gate},({want}),"{asm}")')
    assert next(words,None) is None
    (out/'generated.inc').write_text('\n'.join(code)+'\n')
    print(len(cases),'cases')
emit()
