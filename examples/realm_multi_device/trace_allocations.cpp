// Optional, diagnostic-only preload. Forward unchanged calls and report the
// actual HIP errors before Realm's assertion or Mneme's error translation.
#include <hip/hip_runtime.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>

template <class Fn> static Fn next(const char *name) {
  auto fn = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, name));
  if (!fn) { std::fprintf(stderr, "dlsym(%s): %s\n", name, dlerror()); std::abort(); }
  return fn;
}

extern "C" hipError_t hipMalloc(void **ptr, size_t bytes) {
  static auto real = next<hipError_t (*)(void **, size_t)>("hipMalloc");
  int device = -1;
  (void)hipGetDevice(&device);
  hipError_t e = real(ptr, bytes);
  std::fprintf(stderr, "[alloc-trace] hipMalloc current=%d bytes=%zu -> %d (%s)\n",
               device, bytes, int(e), hipGetErrorString(e));
  return e;
}

extern "C" hipError_t hipMemCreate(hipMemGenericAllocationHandle_t *handle,
                                   size_t bytes, const hipMemAllocationProp *prop,
                                   unsigned long long flags) {
  static auto real = next<decltype(&hipMemCreate)>("hipMemCreate");
  hipError_t e = real(handle, bytes, prop, flags);
  std::fprintf(stderr, "[alloc-trace] hipMemCreate backing_device=%d bytes=%zu -> %d (%s)\n",
               prop->location.id, bytes, int(e), hipGetErrorString(e));
  return e;
}
