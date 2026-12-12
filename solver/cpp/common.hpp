#pragma once

#ifdef __wasm__
using uint8_t  = __UINT8_TYPE__;
using uint16_t = __UINT16_TYPE__;
using uint32_t = __UINT32_TYPE__;
using int32_t  = __INT32_TYPE__;
using uint64_t = __UINT64_TYPE__;
using size_t   = __SIZE_TYPE__;
#else
#include <cstdint>
#include <cstddef>
#endif

namespace puzzle {

constexpr int32_t METRIC_STM = 0; // Single-Tile Moves (each tile shift = 1)
constexpr int32_t METRIC_MTM = 1; // Multi-Tile Moves (each aligned row/col slide = 1)

constexpr int32_t STATUS_OK          = 0;
constexpr int32_t STATUS_INVALID     = -1;
constexpr int32_t STATUS_UNSUPPORTED = -2;
constexpr int32_t STATUS_OVERFLOW    = -3;

constexpr uint32_t MAX_OUTPUT_MOVES = 1024;

struct SolveResult {
  int32_t status;       // STATUS_*
  int32_t numInputs;    // Number of tapped cell indices written to output
  int32_t totalStm;     // Exact STM count of returned solution
  int32_t optimalStm;   // Optimal STM distance (when known, else -1)
  int32_t optimalMtm;   // Optimal MTM distance (when known, else -1)
  int32_t nodes;        // Search nodes / table steps for diagnostics
};

inline bool isValidPermutation(const uint8_t* board, int32_t total) {
  if (total <= 0 || total > 64) return false;
  uint64_t seen = 0;
  for (int32_t i = 0; i < total; ++i) {
    uint8_t v = board[i];
    if (v >= static_cast<uint8_t>(total)) return false;
    uint64_t bit = uint64_t{1} << v;
    if (seen & bit) return false;
    seen |= bit;
  }
  return true;
}

inline bool isSolvable2D(const uint8_t* board, int32_t n) {
  const int32_t total = n * n;
  if (!isValidPermutation(board, total)) return false;
  int32_t inv = 0;
  int32_t blankIdx = -1;
  for (int32_t i = 0; i < total; ++i) {
    const uint8_t a = board[i];
    if (a == 0) {
      blankIdx = i;
      continue;
    }
    for (int32_t j = i + 1; j < total; ++j) {
      const uint8_t b = board[j];
      if (b != 0 && a > b) ++inv;
    }
  }
  if (blankIdx < 0) return false;
  if (n & 1) {
    return (inv & 1) == 0;
  }
  const int32_t blankRowFromBottom = n - (blankIdx / n);
  return ((inv + blankRowFromBottom) & 1) == 1;
}

} // namespace puzzle
