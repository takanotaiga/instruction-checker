// A library may publish execution policy objects and only some algorithms.
// Instantiate only the overload selected by the actual argument types.
// For missing overloads the non-policy signature supplies the result type;
// no non-policy implementation runs under a policy label.
#ifdef IC_HAS_POLICY
#define ALG_SHARED ALG_ROW
#define ALG_CLASSIC ALG_ROW
#define ALG_CALL(op, ...)                                                       \
  []<class... Args>(Args&&... args) -> decltype(auto) {                         \
    if constexpr (requires {                                                   \
      std::op(std::execution::ALG_POLICY, std::forward<Args>(args)...);          \
    }) {                                                                       \
      return std::op(std::execution::ALG_POLICY, std::forward<Args>(args)...);   \
    } else {                                                                   \
      return missing_overload<decltype(std::op(std::forward<Args>(args)...))>();\
    }                                                                          \
  }(__VA_ARGS__)
#else
#define ALG_SHARED ALG_SKIP
#define ALG_CLASSIC ALG_SKIP
#endif
#include "matrix.inc"
#include "policy.inc"
#undef ALG_PREFIX
#undef ALG_POLICY
#undef IC_HAS_POLICY
#undef ALG_CALL
#undef ALG_SHARED
#undef ALG_CLASSIC
