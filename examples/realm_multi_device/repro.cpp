#include <realm.h>
#include <cstdio>

// Run with -ll:gpu 4 -ll:fsize 64000 to reproduce the startup failure.
int main(int argc, char **argv) {
  Realm::Runtime runtime;
  std::puts("Initializing Realm (framebuffer allocations happen here)");
  std::fflush(stdout);
  if (!runtime.init(&argc, &argv)) return 1;
  std::printf("PASS: Realm initialized with %zu GPU processors\n",
              Realm::Machine::ProcessorQuery(Realm::Machine::get_machine())
                  .only_kind(Realm::Processor::TOC_PROC).count());
  runtime.shutdown();
  return runtime.wait_for_shutdown();
}
