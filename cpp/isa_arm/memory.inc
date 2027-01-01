struct Memory {
  const char *name;
  bool (*run)(U, U);
};
struct Registers {
  U first, second, base;
};
using Access = Registers (*)(void *, U, U);

static bool memory_check(U a, U b, unsigned bytes, bool write, bool pair, bool sign, unsigned width,
                         int displacement, int writeback, Access execute) {
  // Both CI targets are little-endian. The complete surrounding buffer is
  // checked, including the guards on both sides of the addressed bytes.
  alignas(64) std::array<unsigned char, 192> memory{};
  memory.fill(0xa5);
  auto *base = memory.data() + 64;
  auto *at = base + displacement;
  if (!write) {
    std::memcpy(at, &a, bytes);
    if (pair)
      std::memcpy(at + bytes, &b, bytes);
  }
  auto expected = memory;
  if (write) {
    std::memcpy(expected.data() + 64 + displacement, &a, bytes);
    if (pair)
      std::memcpy(expected.data() + 64 + displacement + bytes, &b, bytes);
  }
  const U sentinel = 0xbaadbeefecabcdefULL;
  auto actual = execute(base, write ? a : sentinel, write ? b : sentinel);
  auto convert = [=](U value) {
    if (write || bytes == 8)
      return value;
    U mask = (U{1} << (8 * bytes)) - 1;
    U result = sign ? extend(value, 8 * bytes) : value & mask;
    return width == 32 ? result & UINT32_MAX : result;
  };
  auto dest = reinterpret_cast<U>(base + writeback);
  if (actual.first == convert(a) && (!pair || actual.second == convert(b)) && actual.base == dest &&
      memory == expected)
    return true;
  size_t mismatch = 0;
  while (mismatch < memory.size() && memory[mismatch] == expected[mismatch])
    ++mismatch;
  std::fprintf(stderr,
               "input=%llx:%llx expected=%llx:%llx base=%llx actual=%llx:%llx base=%llx "
               "first_bad_byte=%zu\n",
               (unsigned long long)a, (unsigned long long)b, (unsigned long long)convert(a),
               (unsigned long long)convert(b), (unsigned long long)dest,
               (unsigned long long)actual.first, (unsigned long long)actual.second,
               (unsigned long long)actual.base, mismatch);
  return false;
}

// clang-format off
#define MEM(op,form,regs,addr,bytes,write,pair,sign,width,offset,wb) \
 {"isa.arm64." #op "." #form, +[](U a,U b){return memory_check(a,b,bytes,write,pair,sign,width,offset,wb, \
    +[](void* ptr,U first,U second){ \
      U base=reinterpret_cast<U>(ptr); \
      asm volatile("mov x9,%x0\n\tmov x10,%x1\n\tmov x11,%x2\n\tmov x12,#16\n\t" \
                   #op " " regs "," addr "\n\tmov %x0,x9\n\tmov %x1,x10\n\tmov %x2,x11" \
                   : "+&r"(first),"+&r"(second),"+&r"(base) : : "x9","x10","x11","x12","memory"); \
      return Registers{first,second,base};});}},
#define SINGLE(op,p,n,w,s,bits) \
 MEM(op,p##_offset,#p "9","[x11,#16]",n,w,false,s,bits,16,0) \
 MEM(op,p##_reg,#p "9","[x11,x12]",n,w,false,s,bits,16,0) \
 MEM(op,p##_uxtw,#p "9","[x11,w12,uxtw]",n,w,false,s,bits,16,0) \
 MEM(op,p##_sxtw,#p "9","[x11,w12,sxtw]",n,w,false,s,bits,16,0) \
 MEM(op,p##_pre,#p "9","[x11,#-16]!",n,w,false,s,bits,-16,-16) \
 MEM(op,p##_post,#p "9","[x11],#16",n,w,false,s,bits,0,16)
#define UNSCALED(op,p,n,w,s,bits) \
 MEM(op,p##_unscaled,#p "9","[x11,#-8]",n,w,false,s,bits,-8,0) \
 MEM(op,p##_unaligned,#p "9","[x11,#3]",n,w,false,s,bits,3,0)
#define FAMILY(X,load,store) \
 X(load,w,4,false,false,32) X(load,x,8,false,false,64) \
 X(load##b,w,1,false,false,32) X(load##h,w,2,false,false,32) \
 X(load##sb,w,1,false,true,32) X(load##sh,w,2,false,true,32) \
 X(load##sb,x,1,false,true,64) X(load##sh,x,2,false,true,64) \
 X(load##sw,x,4,false,true,64) \
 X(store,w,4,true,false,32) X(store,x,8,true,false,64) \
 X(store##b,w,1,true,false,32) X(store##h,w,2,true,false,32)
#define PAIRED(op,p,n,w,s,bits) \
 MEM(op,p##_offset,#p "9," #p "10","[x11,#16]",n,w,true,s,bits,16,0) \
 MEM(op,p##_pre,#p "9," #p "10","[x11,#-16]!",n,w,true,s,bits,-16,-16) \
 MEM(op,p##_post,#p "9," #p "10","[x11],#16",n,w,true,s,bits,0,16)
static const Memory memory_probes[]={
 FAMILY(SINGLE,ldr,str)
 FAMILY(UNSCALED,ldur,stur)
 FAMILY(UNSCALED,ldtr,sttr)
 PAIRED(ldp,w,4,false,false,32)
 PAIRED(ldp,x,8,false,false,64)
 PAIRED(ldpsw,x,4,false,true,64)
 PAIRED(stp,w,4,true,false,32)
 PAIRED(stp,x,8,true,false,64)
 MEM(ldnp,w_offset,"w9,w10","[x11,#16]",4,false,true,false,32,16,0)
 MEM(ldnp,x_offset,"x9,x10","[x11,#16]",8,false,true,false,64,16,0)
 MEM(stnp,w_offset,"w9,w10","[x11,#16]",4,true,true,false,32,16,0)
 MEM(stnp,x_offset,"x9,x10","[x11,#16]",8,true,true,false,64,16,0)
#undef MEM
#undef SINGLE
#undef UNSCALED
#undef FAMILY
#undef PAIRED
};
// clang-format on
