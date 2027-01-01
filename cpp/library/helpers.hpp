using Extended = long double;
using BitsEngine = independent_bits_engine<mt19937, 16, uint32_t>;
inline int raw_source[]{3, 5};

// Restrict mutating filesystem cases to an exclusive, per-case temporary
// directory.
struct Scratch {
  fs::path dir;
  fs::path file;
  fs::path other;
  Scratch() {
    auto pattern = (fs::temp_directory_path() / "ic-XXXXXX").string();
    if (!::mkdtemp(pattern.data()))
      throw runtime_error("mkdtemp");
    dir = pattern;
    file = dir / "file";
    other = dir / "other";
    ofstream(file, ios::binary) << "abc";
  }
  ~Scratch() {
    error_code e;
    fs::remove_all(dir, e);
  }
};
inline int variadic_sum(int first, ...) {
  va_list a, b;
  va_start(a, first);
  va_copy(b, a);
  int n = va_arg(a, int) + va_arg(b, int);
  va_end(a);
  va_end(b);
  return n;
}
inline int compare_ints(const void *a, const void *b) {
  auto x = *static_cast<const int *>(a), y = *static_cast<const int *>(b);
  return (x > y) - (x < y);
}
inline volatile sig_atomic_t received = 0;
inline void handle_signal(int value) { received = value; }
inline bool jump_back() {
  jmp_buf env;
  if (setjmp(env) == 0)
    longjmp(env, 1);
  return true;
}
struct CFile {
  FILE *fp = std::tmpfile();
  CFile() {
    if (!fp)
      throw runtime_error("tmpfile");
  }
  ~CFile() {
    if (fp)
      std::fclose(fp);
  }
};
using unsigned_long = unsigned long;
using long_long = long long;
using unsigned_long_long = unsigned long long;

// Worker-only exit paths. A distinct code verifies that the expected handler
// ran.
inline void expected_exit() { std::_Exit(73); }
inline void expected_abort(int signal) {
  std::_Exit(signal == SIGABRT ? 73 : 10);
}
inline int print_args(FILE *f, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int n = std::vfprintf(f, fmt, args);
  va_end(args);
  return n;
}
inline int scan_args(FILE *f, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int n = std::vfscanf(f, fmt, args);
  va_end(args);
  return n;
}
inline int wide_print_args(FILE *f, const wchar_t *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int n = std::vfwprintf(f, fmt, args);
  va_end(args);
  return n;
}
inline int wide_scan_args(FILE *f, const wchar_t *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int n = std::vfwscanf(f, fmt, args);
  va_end(args);
  return n;
}
inline int print_buffer(char *b, size_t n, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int count = std::vsnprintf(b, n, fmt, args);
  va_end(args);
  return count;
}
inline int scan_buffer(const char *b, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int count = std::vsscanf(b, fmt, args);
  va_end(args);
  return count;
}
inline int wide_print_buffer(wchar_t *b, size_t n, const wchar_t *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int count = std::vswprintf(b, n, fmt, args);
  va_end(args);
  return count;
}
inline int wide_scan_buffer(const wchar_t *b, const wchar_t *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int count = std::vswscanf(b, fmt, args);
  va_end(args);
  return count;
}
// Standard-stream operations run only in a fresh worker. Redirect before any
// I/O so no case reads the caller's terminal or writes to the result table.
inline bool input_fixture() { return std::ungetc('7', stdin) == '7'; }
inline bool wide_input_fixture() { return std::ungetwc(L'7', stdin) == L'7'; }
inline bool redirect_output(FILE *stream) {
  return std::freopen("/dev/null", "w", stream) != nullptr;
}
#define STD_ARGS(name, type, fn)                                               \
  inline int name(const type *fmt, ...) {                                      \
    va_list args;                                                              \
    va_start(args, fmt);                                                       \
    int n = std::fn(fmt, args);                                                \
    va_end(args);                                                              \
    return n;                                                                  \
  }
STD_ARGS(print_standard, char, vprintf)
STD_ARGS(scan_standard, char, vscanf)
STD_ARGS(wprint_standard, wchar_t, vwprintf)
STD_ARGS(wscan_standard, wchar_t, vwscanf)
#undef STD_ARGS
inline int print_fixed(char *buf, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int n = std::vsprintf(buf, fmt, args);
  va_end(args);
  return n;
}

// libstdc++ and libc++ use different element types for some distribution
// observers. Compare the specified values independently of the return type.
template <class T, class U> bool observed(const T &a, const U &b) {
  return a == b;
}
template <class T, class U>
bool observed(const vector<T> &a, const vector<U> &b) {
  return ranges::equal(a, b);
}
