cmake_minimum_required(VERSION 3.28)
project(realm_multi_device_repro LANGUAGES C CXX)
find_package(hip CONFIG REQUIRED)

# Build Realm separately with HIP and no networking or optional libraries.
set(REALM_SOURCE_DIR "" CACHE PATH "Path to an unpacked Realm source tree")
if(NOT EXISTS "${REALM_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Set REALM_SOURCE_DIR to an existing Realm source tree")
endif()
set(REALM_ENABLE_HIP ON CACHE BOOL "" FORCE)
foreach(feature CUDA HDF5 MPI UCX GASNETEX GASNETEX_WRAPPER OPENMP KOKKOS
                HWLOC PAPI CPPTRACE PREALM PYTHON SHM AIO LLVM)
  set(REALM_ENABLE_${feature} OFF CACHE BOOL "" FORCE)
endforeach()
foreach(part TESTS EXAMPLES BENCHMARKS TUTORIALS DOCS)
  set(REALM_BUILD_${part} OFF CACHE BOOL "" FORCE)
endforeach()
set(REALM_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(REALM_ENABLE_LTO OFF CACHE BOOL "" FORCE)
add_subdirectory("${REALM_SOURCE_DIR}" realm)

add_executable(realm_multi_device_repro repro.cpp)
target_compile_features(realm_multi_device_repro PRIVATE cxx_std_17)
target_link_libraries(realm_multi_device_repro PRIVATE Realm::Realm hip::host)
add_library(trace_allocations SHARED trace_allocations.cpp)
target_link_libraries(trace_allocations PRIVATE hip::host ${CMAKE_DL_LIBS})
# No GPU launch instrumentation is needed: runtime initialization allocates
# each GPU's framebuffer, and Mneme intercepts those hipMalloc calls.
