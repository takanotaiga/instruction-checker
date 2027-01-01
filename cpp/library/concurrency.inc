// Atomic member operations. Each specialization uses the same independent
// oracle for the old and new values. No concurrent access to non-atomic data.
#define IC_ATOM(kind, type, id, ...) \
  PROBE(kind.type.id, using T=type; alignas(alignof(T) < 8 ? 8 : alignof(T)) T storage=1; \
        kind<T> x(storage); __VA_ARGS__)
#define IC_ATOMIC_BASE(kind, type) \
  IC_ATOM(kind,type,is_lock_free.consistency, return x.is_lock_free() || !kind<T>::is_always_lock_free;) \
  IC_ATOM(kind,type,load.initial, return x.load()==T(1);) \
  IC_ATOM(kind,type,load.relaxed, return x.load(memory_order_relaxed)==T(1);) \
  IC_ATOM(kind,type,store.zero, x.store(T{});return x.load()==T{};) \
  IC_ATOM(kind,type,store.release, x.store(T{},memory_order_release);return x.load(memory_order_acquire)==T{};) \
  IC_ATOM(kind,type,conversion.initial, return static_cast<T>(x)==T(1);) \
  IC_ATOM(kind,type,assign.zero,T r=(x=T{});return r==T{} && x.load()==T{};) \
  IC_ATOM(kind,type,exchange.replace, return x.exchange(T{})==T(1) && x.load()==T{};) \
  IC_ATOM(kind,type,exchange.acq_rel, return x.exchange(T{},memory_order_acq_rel)==T(1) && x.load()==T{};) \
  IC_ATOM(kind,type,compare_exchange_strong.match, T expected=1; return x.compare_exchange_strong(expected,T{}) && x.load()==T{};) \
  IC_ATOM(kind,type,compare_exchange_strong.mismatch, T expected{}; return !x.compare_exchange_strong(expected,T{},memory_order_acq_rel,memory_order_acquire) && expected==T(1);) \
  IC_ATOM(kind,type,compare_exchange_weak.match,T expected=1;while(!x.compare_exchange_weak(expected,T{},memory_order_relaxed)) if(expected!=T(1))return false;return x.load()==T{};) \
  IC_ATOM(kind,type,compare_exchange_weak.mismatch,T expected{};return !x.compare_exchange_weak(expected,T{},memory_order_seq_cst,memory_order_relaxed) && expected==T(1);) \
  IC_ATOM(kind,type,wait.changed,x.wait(T{});return x.load()==T(1);)
#define IC_ATOMIC_ARITH(kind, type) \
  IC_ATOM(kind,type,fetch_add.normal, return x.fetch_add(3)==1 && x.load()==4;) \
  IC_ATOM(kind,type,fetch_sub.normal, return x.fetch_sub(1)==1 && x.load()==0;) \
  IC_ATOM(kind,type,add_assign.normal, return (x+=3)==4 && x.load()==4;) \
  IC_ATOM(kind,type,sub_assign.normal, return (x-=1)==0 && x.load()==0;)
#define IC_ATOMIC_BITS(kind, type) \
  IC_ATOM(kind,type,fetch_and.normal, return x.fetch_and(2)==1 && x.load()==0;) \
  IC_ATOM(kind,type,fetch_or.normal, return x.fetch_or(2)==1 && x.load()==3;) \
  IC_ATOM(kind,type,fetch_xor.normal, return x.fetch_xor(3)==1 && x.load()==2;) \
  IC_ATOM(kind,type,and_assign.normal, return (x&=2)==0 && x.load()==0;) \
  IC_ATOM(kind,type,or_assign.normal, return (x|=2)==3 && x.load()==3;) \
  IC_ATOM(kind,type,xor_assign.normal, return (x^=3)==2 && x.load()==2;) \
  IC_ATOM(kind,type,post_increment.normal, return x++==1 && x.load()==2;) \
  IC_ATOM(kind,type,post_decrement.normal, return x--==1 && x.load()==0;) \
  IC_ATOM(kind,type,pre_increment.normal, return ++x==2 && x.load()==2;) \
  IC_ATOM(kind,type,pre_decrement.normal, return --x==0 && x.load()==0;)
#define IC_ATOMIC_INTEGER(kind,type) IC_ATOMIC_BASE(kind,type) IC_ATOMIC_ARITH(kind,type) IC_ATOMIC_BITS(kind,type)
#define IC_ATOMIC_TYPES(kind) \
  IC_ATOMIC_BASE(kind,bool) \
  IC_ATOMIC_INTEGER(kind,int) \
  IC_ATOMIC_INTEGER(kind,unsigned) \
  IC_ATOMIC_INTEGER(kind,int8_t) \
  IC_ATOMIC_INTEGER(kind,uint8_t) \
  IC_ATOMIC_INTEGER(kind,int16_t) \
  IC_ATOMIC_INTEGER(kind,uint16_t) \
  IC_ATOMIC_INTEGER(kind,int32_t) \
  IC_ATOMIC_INTEGER(kind,uint32_t) \
  IC_ATOMIC_INTEGER(kind,int64_t) \
  IC_ATOMIC_INTEGER(kind,uint64_t) \
  IC_ATOMIC_BASE(kind,float) \
  IC_ATOMIC_BASE(kind,double)
#define IC_ATOMIC_PTR(kind,id,...) \
  PROBE(kind.pointer.id, int data[3]{};alignas(8) int* storage=data+1;kind<int*> x(storage);__VA_ARGS__)
#define IC_ATOMIC_POINTERS(kind) \
  IC_ATOMIC_PTR(kind,store.null,x.store(nullptr);return x.load()==nullptr;) \
  IC_ATOMIC_PTR(kind,load.initial,return x.load()==&data[1];) \
  IC_ATOMIC_PTR(kind,exchange.replace,return x.exchange(data)==data+1 && x.load()==data;) \
  IC_ATOMIC_PTR(kind,compare_exchange_strong.match,int *expected=data+1;return x.compare_exchange_strong(expected,data) && x.load()==data;) \
  IC_ATOMIC_PTR(kind,compare_exchange_weak.mismatch,int *expected=data;return !x.compare_exchange_weak(expected,data) && expected==data+1;) \
  IC_ATOMIC_PTR(kind,fetch_add.normal,return x.fetch_add(1)==data+1 && x.load()==data+2;) \
  IC_ATOMIC_PTR(kind,fetch_sub.normal,return x.fetch_sub(1)==data+1 && x.load()==data;) \
  IC_ATOMIC_PTR(kind,add_assign.normal,return (x+=1)==data+2 && x.load()==data+2;) \
  IC_ATOMIC_PTR(kind,sub_assign.normal,return (x-=1)==data && x.load()==data;) \
  IC_ATOMIC_PTR(kind,post_increment.normal,return x++==data+1 && x.load()==data+2;) \
  IC_ATOMIC_PTR(kind,post_decrement.normal,return x--==data+1 && x.load()==data;) \
  IC_ATOMIC_PTR(kind,pre_increment.normal,return ++x==data+2 && x.load()==data+2;) \
  IC_ATOMIC_PTR(kind,pre_decrement.normal,return --x==data && x.load()==data;)
IC_ATOMIC_TYPES(atomic)
IC_ATOMIC_POINTERS(atomic)
#ifdef __cpp_lib_atomic_float
IC_ATOMIC_ARITH(atomic,float)
IC_ATOMIC_ARITH(atomic,double)
#else
UNSUPPORTED(atomic.floating.arithmetic)
#endif
#ifdef __cpp_lib_atomic_ref
IC_ATOMIC_TYPES(atomic_ref)
IC_ATOMIC_POINTERS(atomic_ref)
IC_ATOMIC_ARITH(atomic_ref,float)
IC_ATOMIC_ARITH(atomic_ref,double)
PROBE(atomic_ref.int.shared_storage,alignas(atomic_ref<int>::required_alignment) int n=1;
      {atomic_ref<int> x(n);auto y=x;y.store(2); if(x.load()!=2)return false;} return n==2;)
#else
UNSUPPORTED(atomic_ref)
#endif
#undef IC_ATOM
#undef IC_ATOMIC_BASE
#undef IC_ATOMIC_ARITH
#undef IC_ATOMIC_BITS
#undef IC_ATOMIC_INTEGER
#undef IC_ATOMIC_TYPES
#undef IC_ATOMIC_PTR
#undef IC_ATOMIC_POINTERS

// Threaded notification checks may observe the store before entering wait.
#define IC_NOTIFY(id, fn) \
  PROBE(id, atomic<int> x{0};thread t([&]{x.store(1,memory_order_release);fn;}); \
         x.wait(0,memory_order_acquire);t.join();return x.load()==1;)
IC_NOTIFY(atomic.int.notify_one,x.notify_one())
IC_NOTIFY(atomic.int.notify_all,x.notify_all())
IC_NOTIFY(atomic_notify_one,atomic_notify_one(&x))
IC_NOTIFY(atomic_notify_all,atomic_notify_all(&x))
#undef IC_NOTIFY
#ifdef __cpp_lib_atomic_ref
#define IC_NOTIFY_REF(fn) \
  PROBE(atomic_ref.int.fn,alignas(atomic_ref<int>::required_alignment) int data=0;atomic_ref<int> x(data); \
        thread t([&]{x.store(1);x.fn();});x.wait(0);t.join();return x.load()==1;)
IC_NOTIFY_REF(notify_one)
IC_NOTIFY_REF(notify_all)
#undef IC_NOTIFY_REF
#endif
#define IC_ATOMIC_FREE(id, ...) PROBE(id, atomic<int> x{3};__VA_ARGS__)
IC_ATOMIC_FREE(atomic_is_lock_free,return atomic_is_lock_free(&x)==x.is_lock_free();)
IC_ATOMIC_FREE(atomic_load,return atomic_load(&x)==3;)
IC_ATOMIC_FREE(atomic_load_explicit,return atomic_load_explicit(&x,memory_order_acquire)==3;)
IC_ATOMIC_FREE(atomic_store,atomic_store(&x,7);return x.load()==7;)
IC_ATOMIC_FREE(atomic_store_explicit,atomic_store_explicit(&x,7,memory_order_release);return x.load()==7;)
IC_ATOMIC_FREE(atomic_exchange,return atomic_exchange(&x,7)==3 && x.load()==7;)
IC_ATOMIC_FREE(atomic_exchange_explicit,return atomic_exchange_explicit(&x,7,memory_order_acq_rel)==3 && x.load()==7;)
IC_ATOMIC_FREE(atomic_compare_exchange_weak,int n=3;while(!atomic_compare_exchange_weak(&x,&n,7)) if(n!=3)return false;return x.load()==7;)
IC_ATOMIC_FREE(atomic_compare_exchange_weak_explicit,int n=0;return !atomic_compare_exchange_weak_explicit(&x,&n,7,memory_order_acq_rel,memory_order_acquire)&&n==3;)
IC_ATOMIC_FREE(atomic_compare_exchange_strong,int n=3;return atomic_compare_exchange_strong(&x,&n,7)&&x.load()==7;)
IC_ATOMIC_FREE(atomic_compare_exchange_strong_explicit,int n=0;return !atomic_compare_exchange_strong_explicit(&x,&n,7,memory_order_acq_rel,memory_order_acquire)&&n==3;)
#define IC_FETCH(fn,result) \
  IC_ATOMIC_FREE(fn, return fn(&x,5)==3 && x.load()==result;) \
  IC_ATOMIC_FREE(fn##_explicit,return fn##_explicit(&x,5,memory_order_relaxed)==3 && x.load()==result;)
IC_FETCH(atomic_fetch_add,8)
IC_FETCH(atomic_fetch_sub,-2)
IC_FETCH(atomic_fetch_and,1)
IC_FETCH(atomic_fetch_or,7)
IC_FETCH(atomic_fetch_xor,6)
#undef IC_FETCH
IC_ATOMIC_FREE(atomic_wait,atomic_wait(&x,0);return x.load()==3;)
IC_ATOMIC_FREE(atomic_wait_explicit,atomic_wait_explicit(&x,0,memory_order_relaxed);return x.load()==3;)
#undef IC_ATOMIC_FREE
PROBE(atomic_thread_fence.release_acquire,
      int data=0;atomic<bool> ready{false};
      thread t([&]{data=42;atomic_thread_fence(memory_order_release);ready.store(true,memory_order_relaxed);});
      while(!ready.load(memory_order_relaxed))this_thread::yield();
      atomic_thread_fence(memory_order_acquire);int observed=data;t.join();return observed==42;)
PROBE(atomic_signal_fence.seq_cst,volatile sig_atomic_t flag=1;atomic_signal_fence(memory_order_seq_cst);return flag==1;)
EXPECT(kill_dependency,kill_dependency(42)==42)

#define IC_FLAG(id, ...) PROBE(id,atomic_flag f{};__VA_ARGS__)
IC_FLAG(atomic_flag.test,return !f.test();)
IC_FLAG(atomic_flag.test_and_set,return !f.test_and_set() && f.test();)
IC_FLAG(atomic_flag.clear,f.test_and_set();f.clear();return !f.test();)
IC_FLAG(atomic_flag.wait,f.wait(true);return !f.test();)
IC_FLAG(atomic_flag.notify_one,thread t([&]{f.test_and_set();f.notify_one();});f.wait(false);t.join();return f.test();)
IC_FLAG(atomic_flag.notify_all,thread t([&]{f.test_and_set();f.notify_all();});f.wait(false);t.join();return f.test();)
IC_FLAG(atomic_flag_test_and_set,return !atomic_flag_test_and_set(&f) && f.test();)
IC_FLAG(atomic_flag_test_and_set_explicit,return !atomic_flag_test_and_set_explicit(&f,memory_order_acquire)&&f.test();)
IC_FLAG(atomic_flag_clear,f.test_and_set();atomic_flag_clear(&f);return !f.test();)
IC_FLAG(atomic_flag_clear_explicit,f.test_and_set();atomic_flag_clear_explicit(&f,memory_order_release);return !f.test();)
#undef IC_FLAG
#ifdef __cpp_lib_atomic_shared_ptr
#define IC_SP(id, ...) PROBE(atomic.shared_ptr.id,auto p=make_shared<int>(2);atomic<shared_ptr<int>> a(p);__VA_ARGS__)
IC_SP(load,return a.load()==p;)
IC_SP(store,a.store(nullptr);return !a.load();)
IC_SP(exchange,return a.exchange(nullptr)==p && !a.load();)
IC_SP(compare_exchange_strong,auto q=p;return a.compare_exchange_strong(q,nullptr) && !a.load();)
IC_SP(compare_exchange_weak,shared_ptr<int> q;return !a.compare_exchange_weak(q,nullptr) && q==p;)
IC_SP(wait,a.wait(nullptr);return a.load()==p;)
#undef IC_SP
#define IC_WP(id, ...) PROBE(atomic.weak_ptr.id,auto p=make_shared<int>(2);atomic<weak_ptr<int>> a(p);__VA_ARGS__)
IC_WP(load,return a.load().lock()==p;)
IC_WP(store,a.store({});return a.load().expired();)
IC_WP(exchange,return a.exchange({}).lock()==p && a.load().expired();)
IC_WP(compare_exchange_strong,weak_ptr<int> q=p;return a.compare_exchange_strong(q,{}) && a.load().expired();)
IC_WP(compare_exchange_weak,weak_ptr<int> q;return !a.compare_exchange_weak(q,{}) && q.lock()==p;)
IC_WP(wait,a.wait({});return a.load().lock()==p;)
#undef IC_WP
#else
UNSUPPORTED(atomic.shared_ptr)
UNSUPPORTED(atomic.weak_ptr)
#endif
