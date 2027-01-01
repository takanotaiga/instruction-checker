// Independent reproducer for two C++20 requirements. No ic headers or Rust.
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <utility>

template<class Char> int compare_slice() {
  std::basic_string<Char> s(3, Char('x'));
  try {
    (void)s.compare(4, 1, std::basic_string_view<Char>(s));
  } catch(const std::out_of_range&) {
    return 0;
  }
  return 1;
}

template<class C> int insert_conflict(C a) {
  C b(a);
  auto node=b.extract(b.begin());
  auto found=a.insert(a.end(),std::move(node));
  if (found!=a.begin() || a.size()!=1) return 1;
  return node.empty()?42:0;
}
int main(int argc,char** argv) {
  if(argc!=2) return 2;
  std::string_view key(argv[1]);
  if(key=="string")return compare_slice<char>();
  if(key=="wstring")return compare_slice<wchar_t>();
  if(key=="u8string")return compare_slice<char8_t>();
  if(key=="u16string")return compare_slice<char16_t>();
  if(key=="u32string")return compare_slice<char32_t>();
  if(key=="unordered_map")return insert_conflict(std::unordered_map<int,int>{{1,2}});
  if(key=="unordered_set")return insert_conflict(std::unordered_set<int>{1});
  return 2;
}
