using Extended=long double;
using BitsEngine=independent_bits_engine<mt19937,16,uint32_t>;
inline int raw_source[]{3,5};

// Restrict mutating filesystem cases to an exclusive, per-case temporary directory.
struct Scratch {
  fs::path dir;
  fs::path file;
  fs::path other;
  Scratch(){
    auto pattern=(fs::temp_directory_path()/"ic-XXXXXX").string();
    if(!::mkdtemp(pattern.data())) throw runtime_error("mkdtemp");
    dir=pattern; file=dir/"file"; other=dir/"other";
    ofstream(file,ios::binary)<<"abc";
  }
  ~Scratch(){error_code e;fs::remove_all(dir,e);}
};
inline int variadic_sum(int first, ...) {
 va_list a,b;
 va_start(a,first);
 va_copy(b,a);
 int n=va_arg(a,int)+va_arg(b,int);
 va_end(a);va_end(b);
 return n;
}
inline int compare_ints(const void* a,const void* b) {
 auto x=*static_cast<const int*>(a),y=*static_cast<const int*>(b);
 return (x>y)-(x<y);
}
inline volatile sig_atomic_t received=0;
inline void handle_signal(int value){received=value;}
inline bool jump_back() {
 jmp_buf env;
 if(setjmp(env)==0) longjmp(env,1);
 return true;
}
struct CFile {
 FILE* fp=std::tmpfile();
 CFile(){ if(!fp) throw runtime_error("tmpfile"); }
 ~CFile(){ if(fp) std::fclose(fp); }
};
