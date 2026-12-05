// WG2: one cook, its fingerprint. Built twice by tools/land_bytes.sh, natively and as WebAssembly (run by Node, the
// same .wasm a phone runs), it prints the fingerprint of every land it is asked for; the script checks they all agree.
//   land_bytes <cells> <seed> <threads> [<cells> <seed> <threads> ...]
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "engine/geometry/land.h"

int main(int argc, char** argv) {
  for (int a = 1; a + 2 < argc; a += 3) {
    loop::LandRecipe r;
    r.cells = std::atoi(argv[a]);
    r.seed = static_cast<uint32_t>(std::atoi(argv[a + 1]));
    r.threads = std::atoi(argv[a + 2]);
    const auto t0 = std::chrono::steady_clock::now();
    const loop::Land m = loop::cookLand(r);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%d %u %d %016llx %.0f\n", r.cells, r.seed, r.threads, static_cast<unsigned long long>(m.fingerprint()), ms);
  }
  return 0;
}
