#include "registry.hpp"
extern const Registry base_registry, scalar_registry, alg_registry, containers_registry,
    library_registry, platform_registry;
namespace {
constexpr const Registry *suites[]{&base_registry,       &scalar_registry,  &alg_registry,
                                   &containers_registry, &library_registry, &platform_registry};
const Registry *locate(std::size_t &index) {
  for (auto suite : suites) {
    const auto n = suite->count();
    if (index < n)
      return suite;
    index -= n;
  }
  return nullptr;
}
} // namespace
extern "C" const char *cpp_name(std::size_t i) noexcept {
  const auto *suite = locate(i);
  return suite ? suite->name(i) : nullptr;
}
extern "C" unsigned char cpp_run(std::size_t i) noexcept {
  try {
    const auto *suite = locate(i);
    return suite ? suite->run(i) : 2;
  } catch (...) {
    return 11;
  }
}
