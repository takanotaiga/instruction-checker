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
#ifdef IC_SHARED_ATOMIC
#define IC_SP(id, ...) PROBE(atomic.shared_ptr.id,auto p=make_shared<int>(2);atomic<shared_ptr<int>> a(p);__VA_ARGS__)
#else
#define IC_SP(id, ...) UNSUPPORTED(atomic.shared_ptr.id)
#endif
IC_SP(load,return a.load()==p;)
IC_SP(store,a.store(nullptr);return !a.load();)
IC_SP(exchange,return a.exchange(nullptr)==p && !a.load();)
IC_SP(compare_exchange_strong,auto q=p;return a.compare_exchange_strong(q,nullptr) && !a.load();)
IC_SP(compare_exchange_weak,shared_ptr<int> q;return !a.compare_exchange_weak(q,nullptr) && q==p;)
IC_SP(wait,a.wait(nullptr);return a.load()==p;)
#undef IC_SP
#ifdef IC_WEAK_ATOMIC
#define IC_WP(id, ...) PROBE(atomic.weak_ptr.id,auto p=make_shared<int>(2);atomic<weak_ptr<int>> a(p);__VA_ARGS__)
#else
#define IC_WP(id, ...) UNSUPPORTED(atomic.weak_ptr.id)
#endif
IC_WP(load,return a.load().lock()==p;)
IC_WP(store,a.store({});return a.load().expired();)
IC_WP(exchange,return a.exchange({}).lock()==p && a.load().expired();)
IC_WP(compare_exchange_strong,weak_ptr<int> q=p;return a.compare_exchange_strong(q,{}) && a.load().expired();)
IC_WP(compare_exchange_weak,weak_ptr<int> q;return !a.compare_exchange_weak(q,{}) && q.lock()==p;)
IC_WP(wait,a.wait({});return a.load().lock()==p;)
#undef IC_WP


// Thread and stop-token ownership. All detached tasks own their result state.
#define IC_THREAD(kind) \
  PROBE(kind.joinable.empty,kind t;return !t.joinable();) \
  PROBE(kind.joinable.running,kind t([]{});bool ok=t.joinable();t.join();return ok;) \
  PROBE(kind.join,int value=0;kind t([&]{value=23;});t.join();return value==23 && !t.joinable();) \
  PROBE(kind.detach,promise<int> p;auto f=p.get_future();kind t([q=std::move(p)]() mutable{q.set_value_at_thread_exit(7);});t.detach();return !t.joinable() && f.get()==7;) \
  PROBE(kind.get_id,thread::id observed;kind t([&]{observed=this_thread::get_id();});auto id=t.get_id();t.join();return observed==id && id!=thread::id{};) \
  PROBE(kind.swap,kind a([]{}),b;auto id=a.get_id();a.swap(b);bool ok=!a.joinable() && b.get_id()==id;b.join();return ok;) \
  PROBE(kind.nonmember_swap,kind a([]{}),b;auto id=a.get_id();std::swap(a,b);bool ok=!a.joinable() && b.get_id()==id;b.join();return ok;) \
  PROBE(kind.move_assign,kind a([]{}),b;auto id=a.get_id();b=std::move(a);bool ok=!a.joinable() && b.get_id()==id;b.join();return ok;) \
  PROBE(kind.hardware_concurrency,auto n=kind::hardware_concurrency();return (is_same_v<decltype(n),unsigned>);)
IC_THREAD(thread)
EXPECT(this_thread.get_id,this_thread::get_id()!=thread::id{})
PROBE(this_thread.yield,auto id=this_thread::get_id();this_thread::yield();return id==this_thread::get_id();)
PROBE(this_thread.sleep_for,auto now=chrono::steady_clock::now();this_thread::sleep_for(1ms);return chrono::steady_clock::now()>=now+1ms;)
PROBE(this_thread.sleep_until,auto deadline=chrono::steady_clock::now()+1ms;this_thread::sleep_until(deadline);return chrono::steady_clock::now()>=deadline;)
PROBE(thread.id.stream,ostringstream out;out<<this_thread::get_id();return !out.str().empty();)
PROBE(thread.id.hash,auto id=this_thread::get_id();return hash<thread::id>{}(id)==hash<thread::id>{}(this_thread::get_id());)
EXPECT(thread.id.spaceship,(thread::id{}<=>thread::id{})==0)
#ifdef __cpp_lib_jthread
IC_THREAD(jthread)
PROBE(jthread.get_stop_token,jthread t([]{});return t.get_stop_token().stop_possible();)
PROBE(jthread.get_stop_source,jthread t([]{});return t.get_stop_source().get_token()==t.get_stop_token();)
PROBE(jthread.request_stop,bool stopped=false;jthread t([&](stop_token tok){while(!tok.stop_requested())this_thread::yield();stopped=true;});
      bool ok=t.request_stop();t.join();return ok && stopped;)
PROBE(jthread.destructor,bool stopped=false;{jthread t([&](stop_token tok){while(!tok.stop_requested())this_thread::yield();stopped=true;});}return stopped;)
EXPECT(stop_token.stop_possible.empty,!stop_token{}.stop_possible())
EXPECT(stop_token.stop_requested.empty,!stop_token{}.stop_requested())
PROBE(stop_token.stop_possible.live,stop_source s;return s.get_token().stop_possible();)
PROBE(stop_token.stop_requested.after_request,stop_source s;auto token=s.get_token();s.request_stop();return token.stop_requested();)
PROBE(stop_token.swap,stop_source s;stop_token a=s.get_token(),b;a.swap(b);return b==s.get_token() && !a.stop_possible();)
PROBE(stop_token.nonmember_swap,stop_source s;stop_token a=s.get_token(),b;std::swap(a,b);return b==s.get_token() && !a.stop_possible();)
PROBE(stop_token.equal,stop_source s;return s.get_token()==s.get_token();)
PROBE(stop_token.not_equal,stop_source a,b;return a.get_token()!=b.get_token();)
EXPECT(stop_source.stop_possible.empty,!stop_source(nostopstate).stop_possible())
EXPECT(stop_source.stop_possible.live,stop_source{}.stop_possible())
PROBE(stop_source.stop_requested,stop_source s;s.request_stop();return s.stop_requested();)
PROBE(stop_source.request_stop.first,stop_source s;return s.request_stop();)
PROBE(stop_source.request_stop.repeated,stop_source s;s.request_stop();return !s.request_stop();)
PROBE(stop_source.get_token,stop_source s;return s.get_token().stop_possible();)
PROBE(stop_source.swap,stop_source a,b(nostopstate);a.swap(b);return b.stop_possible() && !a.stop_possible();)
PROBE(stop_source.nonmember_swap,stop_source a,b(nostopstate);std::swap(a,b);return b.stop_possible() && !a.stop_possible();)
PROBE(stop_source.equal,stop_source a,b=a;return a==b;)
PROBE(stop_callback.register,stop_source s;int n=0;stop_callback cb(s.get_token(),[&]{++n;});s.request_stop();return n==1;)
PROBE(stop_callback.already_stopped,stop_source s;s.request_stop();int n=0;stop_callback cb(s.get_token(),[&]{++n;});return n==1;)
PROBE(stop_callback.unregister,stop_source s;int n=0;{stop_callback cb(s.get_token(),[&]{++n;});}s.request_stop();return n==0;)
#else
UNSUPPORTED(jthread)
UNSUPPORTED(stop_token)
UNSUPPORTED(stop_source)
UNSUPPORTED(stop_callback)
#endif
#undef IC_THREAD

// Use another thread for contention. Locking a nonrecursive mutex already
// owned by the current thread is not a valid way to test failure.
#define IC_MUTEX(kind) \
  PROBE(kind.lock,kind m;m.lock();bool blocked=false;thread t([&]{blocked=!m.try_lock();if(!blocked)m.unlock();});t.join();m.unlock();return blocked;) \
  PROBE(kind.try_lock.contended,kind m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock();if(locked)m.unlock();});t.join();return !locked;) \
  PROBE(kind.unlock,kind m;m.lock();m.unlock();bool ok=false;thread t([&]{lock_guard lock(m);ok=true;});t.join();return ok;)
#define IC_TIMED_MUTEX(kind) \
  PROBE(kind.try_lock_for.contended,kind m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock_for(1ms);if(locked)m.unlock();});t.join();return !locked;) \
  PROBE(kind.try_lock_until.contended,kind m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock_until(chrono::steady_clock::now()+1ms);if(locked)m.unlock();});t.join();return !locked;)
#define IC_SHARED_MUTEX(kind) \
  PROBE(kind.lock_shared,kind m;m.lock_shared();bool ok=false;thread t([&]{shared_lock lock(m);ok=true;});t.join();m.unlock_shared();return ok;) \
  PROBE(kind.unlock_shared,kind m;m.lock_shared();m.unlock_shared();unique_lock lock(m);return lock.owns_lock();) \
  PROBE(kind.try_lock_shared.contended,kind m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock_shared();if(locked)m.unlock_shared();});t.join();return !locked;)
IC_MUTEX(mutex)
IC_MUTEX(recursive_mutex)
IC_MUTEX(timed_mutex)
IC_MUTEX(recursive_timed_mutex)
IC_MUTEX(shared_mutex)
IC_MUTEX(shared_timed_mutex)
IC_TIMED_MUTEX(timed_mutex)
IC_TIMED_MUTEX(recursive_timed_mutex)
IC_TIMED_MUTEX(shared_timed_mutex)
IC_SHARED_MUTEX(shared_mutex)
IC_SHARED_MUTEX(shared_timed_mutex)
#undef IC_MUTEX
#undef IC_TIMED_MUTEX
#undef IC_SHARED_MUTEX
PROBE(recursive_mutex.lock.reentrant,recursive_mutex m;lock_guard a(m);lock_guard b(m);return true;)
PROBE(recursive_timed_mutex.lock.reentrant,recursive_timed_mutex m;lock_guard a(m);lock_guard b(m);return true;)
PROBE(shared_timed_mutex.try_lock_shared_for,shared_timed_mutex m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock_shared_for(1ms);if(locked)m.unlock_shared();});t.join();return !locked;)
PROBE(shared_timed_mutex.try_lock_shared_until,shared_timed_mutex m;lock_guard guard(m);bool locked=false;thread t([&]{locked=m.try_lock_shared_until(chrono::steady_clock::now()+1ms);if(locked)m.unlock_shared();});t.join();return !locked;)
PROBE(lock_guard.adopt_lock,mutex m;m.lock();{lock_guard l(m,adopt_lock);}unique_lock next(m);return next.owns_lock();)
PROBE(scoped_lock.multiple,mutex a,b;{scoped_lock guard(a,b);}unique_lock x(a);unique_lock y(b);return x.owns_lock()&&y.owns_lock();)
PROBE(lock.multiple,mutex a,b;unique_lock x(a,defer_lock),y(b,defer_lock);std::lock(x,y);return x.owns_lock()&&y.owns_lock();)
PROBE(try_lock.rollback,mutex a,b;lock_guard guard(b);bool ok=false;thread t([&]{unique_lock x(a,defer_lock),y(b,defer_lock);int i=std::try_lock(x,y);ok=i>=0&&!x.owns_lock()&&!y.owns_lock();});t.join();return ok;)
PROBE(call_once.multiple,once_flag flag;int n=0;auto f=[&]{call_once(flag,[&]{++n;});};thread t(f);f();t.join();return n==1;)
PROBE(call_once.retry,once_flag flag;int n=0;try{call_once(flag,[&]{++n;throw 1;});}catch(int){}call_once(flag,[&]{++n;});return n==2;)

#define IC_LOCK(kind,M) \
  PROBE(kind.owns_lock,M m;kind lock(m);return lock.owns_lock();) \
  PROBE(kind.bool_conversion,M m;kind lock(m);return bool(lock);) \
  PROBE(kind.mutex,M m;kind lock(m,defer_lock);return lock.mutex()==&m;) \
  PROBE(kind.lock,M m;kind lock(m,defer_lock);lock.lock();return lock.owns_lock();) \
  PROBE(kind.unlock,M m;kind lock(m);lock.unlock();return !lock.owns_lock();) \
  PROBE(kind.release,M m;kind lock(m,defer_lock);return lock.release()==&m && lock.mutex()==nullptr;) \
  PROBE(kind.swap,M m;kind a(m);kind<M> b;a.swap(b);return !a && b.mutex()==&m && b.owns_lock();) \
  PROBE(kind.nonmember_swap,M m;kind a(m);kind<M> b;std::swap(a,b);return !a && b.mutex()==&m && b.owns_lock();) \
  PROBE(kind.try_lock,M m;lock_guard guard(m);bool ok=false;thread t([&]{kind lock(m,defer_lock);ok=!lock.try_lock();});t.join();return ok;) \
  PROBE(kind.try_lock_for,M m;lock_guard guard(m);bool ok=false;thread t([&]{kind lock(m,defer_lock);ok=!lock.try_lock_for(1ms);});t.join();return ok;) \
  PROBE(kind.try_lock_until,M m;lock_guard guard(m);bool ok=false;thread t([&]{kind lock(m,defer_lock);ok=!lock.try_lock_until(chrono::steady_clock::now()+1ms);});t.join();return ok;)
IC_LOCK(unique_lock,timed_mutex)
IC_LOCK(shared_lock,shared_timed_mutex)
#undef IC_LOCK

#define IC_CV(kind) \
  PROBE(kind.wait.predicate,kind cv;mutex m;unique_lock l(m);bool ready=false;thread t([&]{lock_guard guard(m);ready=true;cv.notify_one();});cv.wait(l,[&]{return ready;});l.unlock();t.join();return ready;) \
  PROBE(kind.wait_for.timeout,kind cv;mutex m;unique_lock l(m);return !cv.wait_for(l,1ms,[]{return false;});) \
  PROBE(kind.wait_until.timeout,kind cv;mutex m;unique_lock l(m);return !cv.wait_until(l,chrono::steady_clock::now()+1ms,[]{return false;});) \
  PROBE(kind.notify_one,kind cv;mutex m;unique_lock l(m);bool ready=false;thread t([&]{lock_guard guard(m);ready=true;cv.notify_one();});while(!ready)cv.wait(l);l.unlock();t.join();return ready;) \
  PROBE(kind.notify_all,kind cv;mutex m;bool ready=false;int n=0;auto wait=[&]{unique_lock l(m);cv.wait(l,[&]{return ready;});++n;};thread a(wait),b(wait);{lock_guard guard(m);ready=true;}cv.notify_all();a.join();b.join();return n==2;)
IC_CV(condition_variable)
IC_CV(condition_variable_any)
#undef IC_CV
PROBE(notify_all_at_thread_exit,condition_variable cv;mutex m;unique_lock l(m);bool ready=false;
      thread t([&]{unique_lock other(m);ready=true;notify_all_at_thread_exit(cv,std::move(other));});
      cv.wait(l,[&]{return ready;});l.unlock();t.join();return ready;)
#ifdef __cpp_lib_jthread
PROBE(condition_variable_any.wait.stop_token,condition_variable_any cv;mutex m;unique_lock l(m);stop_source s;s.request_stop();return !cv.wait(l,s.get_token(),[]{return false;});)
PROBE(condition_variable_any.wait_for.stop_token,condition_variable_any cv;mutex m;unique_lock l(m);stop_source s;s.request_stop();return !cv.wait_for(l,s.get_token(),1s,[]{return false;});)
PROBE(condition_variable_any.wait_until.stop_token,condition_variable_any cv;mutex m;unique_lock l(m);stop_source s;s.request_stop();return !cv.wait_until(l,s.get_token(),chrono::steady_clock::now()+1s,[]{return false;});)
#endif

// Futures, promises and packaged tasks. Pending and deferred states use a
// deliberately unsatisfied promise, never assumptions about scheduler speed.
#define IC_FUTURE(kind, setup) \
  PROBE(kind.valid.empty,kind<int> f;return !f.valid();) \
  PROBE(kind.valid.live,promise<int> p;auto f=setup;return f.valid();) \
  PROBE(kind.get.value,promise<int> p;auto f=setup;p.set_value(9);return f.get()==9;) \
  PROBE(kind.get.exception,promise<int> p;auto f=setup;p.set_exception(make_exception_ptr(7));try{(void)f.get();}catch(int n){return n==7;}return false;) \
  PROBE(kind.wait,promise<int> p;auto f=setup;thread t([&]{p.set_value(9);});f.wait();t.join();return f.get()==9;) \
  PROBE(kind.wait_for.timeout,promise<int> p;auto f=setup;return f.wait_for(0ms)==future_status::timeout;) \
  PROBE(kind.wait_for.ready,promise<int> p;auto f=setup;p.set_value(9);return f.wait_for(0ms)==future_status::ready;) \
  PROBE(kind.wait_until.timeout,promise<int> p;auto f=setup;return f.wait_until(chrono::steady_clock::now())==future_status::timeout;) \
  PROBE(kind.wait_until.ready,promise<int> p;auto f=setup;p.set_value(9);return f.wait_until(chrono::steady_clock::now())==future_status::ready;)
IC_FUTURE(future,p.get_future())
IC_FUTURE(shared_future,p.get_future().share())
#undef IC_FUTURE
PROBE(future.share,promise<int> p;auto f=p.get_future();auto g=f.share();return !f.valid() && g.valid();)
PROBE(future.get.consumed,promise<int> p;auto f=p.get_future();p.set_value(1);(void)f.get();return !f.valid();)
PROBE(shared_future.get.repeated,promise<int> p;auto f=p.get_future().share();auto g=f;p.set_value(3);return f.get()==3 && g.get()==3 && f.valid();)
PROBE(future.get.broken_promise,future<int> f;{promise<int> p;f=p.get_future();}
      try{(void)f.get();}catch(const future_error& e){return e.code()==future_errc::broken_promise;}return false;)
PROBE(promise.get_future,promise<int> p;return p.get_future().valid();)
PROBE(promise.get_future.repeated,promise<int> p;auto f=p.get_future();try{(void)p.get_future();}catch(const future_error& e){return e.code()==future_errc::future_already_retrieved;}return false;)
PROBE(promise.set_value.lvalue,promise<int> p;int n=9;p.set_value(n);return p.get_future().get()==9;)
PROBE(promise.set_value.rvalue,promise<unique_ptr<int>> p;p.set_value(make_unique<int>(9));return *p.get_future().get()==9;)
PROBE(promise.set_value.repeated,promise<int> p;p.set_value(9);try{p.set_value(3);}catch(const future_error& e){return e.code()==future_errc::promise_already_satisfied;}return false;)
PROBE(promise.set_value.reference,promise<int&> p;int n=9;p.set_value(n);return &p.get_future().get()==&n;)
PROBE(promise.set_value.void,promise<void> p;auto f=p.get_future();p.set_value();f.get();return !f.valid();)
PROBE(promise.set_value_at_thread_exit,promise<int> p;auto f=p.get_future();thread t([&]{p.set_value_at_thread_exit(9);});t.join();return f.get()==9;)
PROBE(promise.set_exception,promise<int> p;p.set_exception(make_exception_ptr(3));try{(void)p.get_future().get();}catch(int n){return n==3;}return false;)
PROBE(promise.set_exception_at_thread_exit,promise<void> p;auto f=p.get_future();thread t([&]{p.set_exception_at_thread_exit(make_exception_ptr(7));});t.join();try{f.get();}catch(int n){return n==7;}return false;)
PROBE(promise.swap,promise<int> a,b;auto f=a.get_future();a.swap(b);b.set_value(7);return f.get()==7;)
PROBE(promise.nonmember_swap,promise<int> a,b;auto f=a.get_future();std::swap(a,b);b.set_value(7);return f.get()==7;)
PROBE(packaged_task.valid.empty,packaged_task<int()> p;return !p.valid();)
PROBE(packaged_task.valid.live,packaged_task<int()> p([]{return 1;});return p.valid();)
PROBE(packaged_task.get_future,packaged_task<int()> p([]{return 1;});return p.get_future().valid();)
PROBE(packaged_task.call,packaged_task<int(int)> p([](int n){return n*n;});auto f=p.get_future();p(5);return f.get()==25;)
PROBE(packaged_task.make_ready_at_thread_exit,packaged_task<int()> p([]{return 7;});auto f=p.get_future();thread t([&]{p.make_ready_at_thread_exit();});t.join();return f.get()==7;)
PROBE(packaged_task.reset,packaged_task<int()> p([]{return 7;});p();p.reset();auto f=p.get_future();p();return f.get()==7;)
PROBE(packaged_task.swap,packaged_task<int()> a([]{return 7;}),b;auto f=a.get_future();a.swap(b);b();return f.get()==7;)
PROBE(packaged_task.nonmember_swap,packaged_task<int()> a([]{return 7;}),b;auto f=a.get_future();std::swap(a,b);b();return f.get()==7;)
PROBE(async.default_policy,auto f=std::async([](int n){return n*n;},3);return f.get()==9;)
PROBE(async.launch_async,auto f=std::async(launch::async,[]{return this_thread::get_id();});return f.get()!=this_thread::get_id();)
PROBE(async.launch_deferred,auto f=std::async(launch::deferred,[]{return this_thread::get_id();});return f.wait_for(0ms)==future_status::deferred && f.get()==this_thread::get_id();)
EXPECT(future_category.name,!string_view(future_category().name()).empty())
EXPECT(future_errc.make_error_code,make_error_code(future_errc::broken_promise).category()==future_category())
EXPECT(future_errc.make_error_condition,make_error_condition(future_errc::no_state).category()==future_category())
PROBE(future_error.code,future_error e(future_errc::no_state);return e.code()==future_errc::no_state;)
PROBE(future_error.what,future_error e(future_errc::no_state);return e.what()!=nullptr;)

EXPECT(latch.max,latch::max()>=2)
PROBE(latch.count_down,latch l(2);l.count_down(2);l.wait();return true;)
PROBE(latch.try_wait.pending,latch l(1);return !l.try_wait();)
PROBE(latch.wait,latch l(1);int n=0;thread t([&]{n=1;l.count_down();});l.wait();int value=n;t.join();return value==1;)
PROBE(latch.arrive_and_wait,latch l(2);int n=0;thread t([&]{n=1;l.arrive_and_wait();});l.arrive_and_wait();int value=n;t.join();return value==1;)
EXPECT(barrier.max,barrier<>::max()>=2)
PROBE(barrier.arrive,int phases=0;barrier b(2,[&]() noexcept{++phases;});auto token=b.arrive(2);b.wait(std::move(token));return phases==1;)
PROBE(barrier.wait,barrier b(2);auto token=b.arrive();thread t([&]{b.arrive_and_wait();});b.wait(std::move(token));t.join();return true;)
PROBE(barrier.arrive_and_wait,int phases=0;barrier b(2,[&]() noexcept{++phases;});thread t([&]{b.arrive_and_wait();});b.arrive_and_wait();t.join();return phases==1;)
PROBE(barrier.arrive_and_drop,barrier b(2);b.arrive_and_drop();b.arrive_and_wait();b.arrive_and_wait();return true;)
#define IC_SEMAPHORE(id,kind) \
  EXPECT(id.max,kind::max()>=1) \
  PROBE(id.release,kind s(0);s.release();s.acquire();return !s.try_acquire();) \
  PROBE(id.acquire,kind s(0);int n=0;thread t([&]{n=7;s.release();});s.acquire();int value=n;t.join();return value==7;) \
  PROBE(id.try_acquire.empty,kind s(0);return !s.try_acquire();) \
  PROBE(id.try_acquire_for.timeout,kind s(0);return !s.try_acquire_for(1ms);) \
  PROBE(id.try_acquire_until.timeout,kind s(0);return !s.try_acquire_until(chrono::steady_clock::now()+1ms);)
IC_SEMAPHORE(binary_semaphore,binary_semaphore)
IC_SEMAPHORE(counting_semaphore,counting_semaphore<3>)
#undef IC_SEMAPHORE
PROBE(counting_semaphore.release.multiple,counting_semaphore<3> s(0);s.release(3);s.acquire();s.acquire();s.acquire();return !s.try_acquire();)

// Some C++20 libraries provide the member APIs but lack the corresponding
// atomic_flag free functions. Detect each expression via dependent ADL.
#define IC_FLAG_FREE(id, expression, check)                                   \
  {"std." #id, []<typename F>(F *) constexpr -> bool (*)() {                   \
     if constexpr (requires(F &flag) { expression; }) {                       \
       return +[]() -> bool { F flag{}; return (check); };                    \
     } else {                                                                 \
       return nullptr;                                                        \
     }                                                                        \
   }(static_cast<atomic_flag *>(nullptr))},
IC_FLAG_FREE(atomic_flag_test,atomic_flag_test(&flag),!atomic_flag_test(&flag))
IC_FLAG_FREE(atomic_flag_test_explicit,atomic_flag_test_explicit(&flag,memory_order_acquire),
             !atomic_flag_test_explicit(&flag,memory_order_acquire))
IC_FLAG_FREE(atomic_flag_wait,atomic_flag_wait(&flag,true),(atomic_flag_wait(&flag,true),!flag.test()))
IC_FLAG_FREE(atomic_flag_wait_explicit,atomic_flag_wait_explicit(&flag,true,memory_order_acquire),
             (atomic_flag_wait_explicit(&flag,true,memory_order_acquire),!flag.test()))
IC_FLAG_FREE(atomic_flag_notify_one,atomic_flag_notify_one(&flag),
             (flag.test_and_set(),atomic_flag_notify_one(&flag),flag.test()))
IC_FLAG_FREE(atomic_flag_notify_all,atomic_flag_notify_all(&flag),
             (flag.test_and_set(),atomic_flag_notify_all(&flag),flag.test()))
#undef IC_FLAG_FREE
PROBE(atomic_init,atomic<int> x;atomic_init(&x,42);return x.load()==42;)
PROBE(atomic.pointer.load.consume,int n=42;atomic<int*> p{&n};return *p.load(memory_order_consume)==42;)

// The shared_ptr free functions are deprecated but remain part of C++20.
#define IC_SHARED_ATOM(id, ...) PROBE(id.shared_ptr,auto p=make_shared<int>(2);auto old=p;auto q=make_shared<int>(3);__VA_ARGS__)
IC_SHARED_ATOM(atomic_load,return atomic_load(&p)==old;)
IC_SHARED_ATOM(atomic_load_explicit,return atomic_load_explicit(&p,memory_order_acquire)==old;)
IC_SHARED_ATOM(atomic_store,atomic_store(&p,q);return p==q;)
IC_SHARED_ATOM(atomic_store_explicit,atomic_store_explicit(&p,q,memory_order_release);return p==q;)
IC_SHARED_ATOM(atomic_exchange,return atomic_exchange(&p,q)==old && p==q;)
IC_SHARED_ATOM(atomic_exchange_explicit,return atomic_exchange_explicit(&p,q,memory_order_acq_rel)==old && p==q;)
IC_SHARED_ATOM(atomic_compare_exchange_strong,return atomic_compare_exchange_strong(&p,&old,q) && p==q;)
IC_SHARED_ATOM(atomic_compare_exchange_strong_explicit,return !atomic_compare_exchange_strong_explicit(&p,&q,old,memory_order_acq_rel,memory_order_acquire) && q==old;)
IC_SHARED_ATOM(atomic_compare_exchange_weak,while(!atomic_compare_exchange_weak(&p,&old,q))if(old!=p)return false;return p==q;)
IC_SHARED_ATOM(atomic_compare_exchange_weak_explicit,return !atomic_compare_exchange_weak_explicit(&p,&q,old,memory_order_acq_rel,memory_order_acquire) && q==old;)
#undef IC_SHARED_ATOM
