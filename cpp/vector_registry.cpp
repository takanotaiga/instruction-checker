#include "registry.hpp"
#include <array>
#include <string_view>
#include <vector>
extern const Registry vector_arm_registry, vector_sveextra_registry, vector_svefp_registry, vector_sve2_registry, vector_svemem_registry, vector_sve_registry, vector_x86_registry,
    vector_extra_registry, vector_legacy_registry, vreg_registry;
namespace {
struct Probe {
  const Registry *suite;
  std::size_t index;
};
using Index = std::array<std::vector<Probe>, 3>;
const Index &inventory() {
  static const Index groups = [] {
    Index entries;
    for (const auto *suite :
         {&vector_arm_registry, &vector_sveextra_registry, &vector_svefp_registry, &vector_sve2_registry, &vector_svemem_registry, &vector_sve_registry, &vector_x86_registry, &vector_extra_registry,
          &vector_legacy_registry, &vreg_registry}) {
      for (std::size_t i = 0; i < suite->count(); ++i) {
        const std::string_view name = suite->name(i);
        unsigned id = name.starts_with("simd.") ? 0
                      : name.starts_with("fp.") ? 1
                                                : 2;
        entries[id].push_back({suite, i});
      }
    }
    return entries;
  }();
  return groups;
}
const Probe *lookup(unsigned id, std::size_t i) {
  const auto &groups = inventory();
  if (id >= groups.size() || i >= groups[id].size())
    return nullptr;
  return &groups[id][i];
}
} // namespace
extern "C" const char *vector_name(unsigned id, std::size_t i) noexcept {
  auto p = lookup(id, i);
  return p ? p->suite->name(p->index) : nullptr;
}
extern "C" unsigned char vector_run(unsigned id, std::size_t i) noexcept {
  try {
    auto p = lookup(id, i);
    return p ? p->suite->run(p->index) : 2;
  } catch (...) {
    return 11;
  }
}
