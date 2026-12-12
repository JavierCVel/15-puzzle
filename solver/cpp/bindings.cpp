#include "common.hpp"
#include "solver_3x3.hpp"

#ifdef __wasm__
#define WASM_EXPORT(name) __attribute__((export_name(name)))
#else
#define WASM_EXPORT(name)
#endif

namespace {

uint8_t  g_input[64];
uint16_t g_output[puzzle::MAX_OUTPUT_MOVES];
int32_t  g_meta[8];

inline void writeMeta(const puzzle::SolveResult& r) {
  g_meta[0] = r.status;
  g_meta[1] = r.numInputs;
  g_meta[2] = r.totalStm;
  g_meta[3] = r.optimalStm;
  g_meta[4] = r.optimalMtm;
  g_meta[5] = r.nodes;
  g_meta[6] = 0;
  g_meta[7] = 0;
}

} // namespace

extern "C" {

WASM_EXPORT("solver_version")
int32_t solver_version() {
  return 1;
}

WASM_EXPORT("solver_get_input_ptr")
uint8_t* solver_get_input_ptr() {
  return g_input;
}

WASM_EXPORT("solver_get_output_ptr")
uint16_t* solver_get_output_ptr() {
  return g_output;
}

WASM_EXPORT("solver_get_meta_ptr")
int32_t* solver_get_meta_ptr() {
  return g_meta;
}

WASM_EXPORT("solver_warmup_3x3")
int32_t solver_warmup_3x3() {
  puzzle::solver3x3::ensureTablesBuilt();
  return 1;
}

WASM_EXPORT("solver_solve_2d")
int32_t solver_solve_2d(int32_t n, int32_t metric) {
  puzzle::SolveResult res{puzzle::STATUS_UNSUPPORTED, 0, 0, -1, -1, 0};
  if (n == 3) {
    res = puzzle::solver3x3::solve(g_input, metric, g_output);
  }
  writeMeta(res);
  return res.status == puzzle::STATUS_OK ? res.numInputs : res.status;
}

// Placeholder ABI for Phase 2 (2x2x2) and Phase 4 (3x3x3, 4x4x4)
WASM_EXPORT("solver_solve_3d")
int32_t solver_solve_3d(int32_t n, int32_t metric) {
  (void)n;
  (void)metric;
  puzzle::SolveResult res{puzzle::STATUS_UNSUPPORTED, 0, 0, -1, -1, 0};
  writeMeta(res);
  return res.status;
}

} // extern "C"
