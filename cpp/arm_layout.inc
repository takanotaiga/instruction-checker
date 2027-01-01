#define INTERLEAVE_CASE(op,n,store,form,id,offset) \
  EXT(simd.neon.op.u8x16.id,has_neon(),([](){return arm_layout::check<n,store,arm_layout::Form::form>(offset);})),
#define INTERLEAVE_MATRIX(op,n,store) \
  INTERLEAVE_CASE(op,n,store,plain,aligned,0) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_1,1) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_2,2) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_3,3) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_7,7) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_8,8) \
  INTERLEAVE_CASE(op,n,store,plain,unaligned_15,15) \
  INTERLEAVE_CASE(op,n,store,plain,page_first_byte,-1) \
  INTERLEAVE_CASE(op,n,store,plain,page_midpoint,-8*n) \
  INTERLEAVE_CASE(op,n,store,plain,page_last_byte,1-16*n) \
  INTERLEAVE_CASE(op,n,store,post,post_index,0) \
  INTERLEAVE_CASE(op,n,store,post,post_index_page,-7) \
  INTERLEAVE_CASE(op,n,store,wrap,v31_wrap,0) \
  INTERLEAVE_CASE(op,n,store,wrap,v31_wrap_page,-3)
INTERLEAVE_MATRIX(ld3,3,false)
INTERLEAVE_MATRIX(st3,3,true)
INTERLEAVE_MATRIX(ld2,2,false)
INTERLEAVE_MATRIX(st2,2,true)
INTERLEAVE_MATRIX(ld4,4,false)
INTERLEAVE_MATRIX(st4,4,true)
#undef INTERLEAVE_MATRIX
#undef INTERLEAVE_CASE
