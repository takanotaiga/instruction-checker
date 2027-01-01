// Only included for execution-policy invocations. Older PSTL versions
// provide algorithms but omit the C++20 shift overloads.
#if defined(__cpp_lib_parallel_algorithm) && !defined(ALG_UNSEQ_MISSING)
{ALG_PREFIX "shift_left.int.middle", shift_test<std::execution::ALG_POLICY,true>()},
{ALG_PREFIX "shift_right.int.middle", shift_test<std::execution::ALG_POLICY,false>()},
#else
ALG_SKIP(shift_left,middle)
ALG_SKIP(shift_right,middle)
#endif

#define POLICY_MEMORY(op, args, expect) \
 ALG_CLASSIC(op, two, std::allocator<int> allocator;int *p=allocator.allocate(2); \
             (void)ALG_CALL(op, args);bool valid=(expect);std::destroy_n(p,2); \
             allocator.deallocate(p,2);return valid;)
#define SOURCE_RANGE b,b+2,p
#define SOURCE_COUNT b,2,p
#define DEST_RANGE p,p+2
#define DEST_COUNT p,2
#define FILL_RANGE p,p+2,7
#define FILL_COUNT p,2,7
POLICY_MEMORY(uninitialized_copy, SOURCE_RANGE, p[0]==1&&p[1]==2)
POLICY_MEMORY(uninitialized_copy_n, SOURCE_COUNT, p[0]==1&&p[1]==2)
POLICY_MEMORY(uninitialized_move, SOURCE_RANGE, p[0]==1&&p[1]==2)
POLICY_MEMORY(uninitialized_move_n, SOURCE_COUNT, p[0]==1&&p[1]==2)
POLICY_MEMORY(uninitialized_fill, FILL_RANGE, p[0]==7&&p[1]==7)
POLICY_MEMORY(uninitialized_fill_n, FILL_COUNT, p[0]==7&&p[1]==7)
POLICY_MEMORY(uninitialized_value_construct, DEST_RANGE, p[0]==0&&p[1]==0)
POLICY_MEMORY(uninitialized_value_construct_n, DEST_COUNT, p[0]==0&&p[1]==0)
#undef POLICY_MEMORY
#undef SOURCE_RANGE
#undef SOURCE_COUNT
#undef FILL_RANGE
#undef FILL_COUNT
#define POLICY_DEFAULT(op,args) \
 ALG_CLASSIC(op, constructor, std::allocator<DefaultValue> allocator; \
             auto p=allocator.allocate(2);(void)ALG_CALL(op,args); \
             bool valid=p[0].value==7&&p[1].value==7;std::destroy_n(p,2); \
             allocator.deallocate(p,2);return valid;)
POLICY_DEFAULT(uninitialized_default_construct, DEST_RANGE)
POLICY_DEFAULT(uninitialized_default_construct_n, DEST_COUNT)
#undef POLICY_DEFAULT
#define POLICY_DESTROY(op,args) \
 ALG_CLASSIC(op, destructor, std::allocator<Destruction> allocator; \
             auto p=allocator.allocate(2);bool flags[2]{}; \
             std::construct_at(p,&flags[0]);std::construct_at(p+1,&flags[1]); \
             (void)ALG_CALL(op,args);allocator.deallocate(p,2);return flags[0]&&flags[1];)
POLICY_DESTROY(destroy, DEST_RANGE)
POLICY_DESTROY(destroy_n, DEST_COUNT)
#undef POLICY_DESTROY
#undef DEST_RANGE
#undef DEST_COUNT
