// The wasm32-wasi C++ runtime is built without exception support, but its
// operator new still refers to these two functions to report a failed
// allocation. In the browser such a failure stops the module.
#include <cstddef>
#include <cstdlib>

extern "C" void* __cxa_allocate_exception(std::size_t) { std::abort(); }
extern "C" void __cxa_throw(void*, void*, void (*)(void*)) { std::abort(); }
