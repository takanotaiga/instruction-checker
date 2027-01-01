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
