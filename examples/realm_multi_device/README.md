# Multiple GPUs per process: Realm / Mneme reproducer

This program initializes Realm with four GPUs and shuts it down. Native execution
succeeds; under Mneme, framebuffer allocations stay on GPU 0 and eventually fail
with out-of-memory.

Tested with ROCM 6.4.3 and four gfx942 GPUs w/ 128GB each

## Build

Clone realm https://github.com/StanfordLegion/realm

```bash
cmake -S examples/realm_multi_device -B build-realm-multi-device \
  -DREALM_SOURCE_DIR=/path/to/realm \
  -DCMAKE_C_COMPILER=/opt/rocm-6.4.3/bin/amdclang \
  -DCMAKE_CXX_COMPILER=/opt/rocm-6.4.3/bin/amdclang++ \
  -DCMAKE_PREFIX_PATH=/opt/rocm-6.4.3 \
  -DCMAKE_HIP_ARCHITECTURES=gfx942 -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build-realm-multi-device -j 12
```

## Run

start a 4-gpu allocation

Each framebuffer is 64,000 MiB (62.5 GiB). The allocations must fit individually on each GPU but
exceed one GPU's capacity in aggregate.

```bash
ulimit -c 0
realm_args=(-ll:gpu 4 -ll:fsize 64000 -ll:ib_fsize 0 \
  -ll:zsize 0 -ll:ib_zsize 0 -ll:csize 8 -ll:cpu 1 -ll:util 1 \
  -ll:pin 0 -hip:dynfb 0 -hip:ipc 0)

# Native: succeeds.
flux run -N 1 --exclusive -n 1 -c 4 -g 4 \
  env -u LD_PRELOAD ./build-realm-multi-device/realm_multi_device_repro "${realm_args[@]}"

# Mneme: aborts during initialization.
record_dir=$(mktemp -d "$PWD/build-realm-multi-device/record-XXXXXX")
mneme record --record-ranks 0 -rdb "$record_dir" -- \
  flux run -N 1 --exclusive -n 1 -c 4 -g 4 \
  ./build-realm-multi-device/realm_multi_device_repro "${realm_args[@]}"
```

Outside Flux, run the executable directly with the same arguments and four
visible GPUs. There are no kernels to record, so an empty database is expected.

## Observed failure

```text
[mneme] [critical] Setting Device ID although it already set and memory is allocated
realm_multi_device_repro: .../realm/hip/hip_module.cc:2259:
void Realm::Hip::GPU::create_fb_memory(RuntimeImpl *, size_t, size_t):
Assertion `ret == hipSuccess' failed.
```

The first two allocations consume 125 GiB on GPU 0. The third still targets
GPU 0, despite the current device being 2, and returns `hipErrorOutOfMemory` (2).
Running one GPU per process avoids this startup failure.

The optional `libtrace_allocations.so` forwards allocation calls unchanged and
logs their arguments and HIP statuses. It is not required to reproduce the
assertion.
