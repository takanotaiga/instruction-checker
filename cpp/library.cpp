#include <unistd.h>
#include "registry.hpp"
#include "library/headers.inc"

namespace library {
using namespace std;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
struct Test {
  const char *name;
  bool (*test)();
};
// Each expression is evaluated by a worker. A missing API must never yield
// PASS.
#define PROBE(id, ...) {"std." #id, []() -> bool { __VA_ARGS__ }},
#define EXPECT(id, ...) {"std." #id, []() -> bool { return (__VA_ARGS__); }},
#define UNSUPPORTED(id) {"std." #id, nullptr},
#include "library/helpers.hpp"
const Test cases[] = {
#include "library/utilities.inc"
#include "library/conversions.inc"
#include "library/traits.inc"
#include "library/number.inc"
#include "library/memory.inc"
#include "library/concurrency.inc"
#include "library/chrono.inc"
#include "library/io.inc"
#include "library/filesystem.inc"
#include "library/c.inc"
};
size_t count() { return size(cases); }
const char *name(size_t i) { return cases[i].name; }
unsigned char run(size_t i) {
  auto fn = cases[i].test;
  return !fn ? 12 : fn() ? 0 : 10;
}
} // namespace library
EXPORT_SUITE(library);
