#pragma once
#include <cstdlib>
#include <string>

namespace colo {

// Reports a broken precondition. A normal build throws E(message). The
// WebAssembly build of the demo page has no exception support, so there the
// program stops instead.
template <class E>
[[noreturn]] inline void fail(const std::string& message) {
#if defined(__cpp_exceptions)
    throw E(message);
#else
    (void)message;
    std::abort();
#endif
}

}  // namespace colo
