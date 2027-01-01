#pragma once
#include <cstddef>
struct Registry {
  std::size_t (*count)();
  const char *(*name)(std::size_t);
  unsigned char (*run)(std::size_t);
};
#define EXPORT_SUITE(id)                                                       \
  extern const Registry id##_registry { id::count, id::name, id::run }
