#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

#include "common.hpp"
#include "solver_3x3.hpp"

using namespace puzzle;

static bool isSolved3x3(const uint8_t b[9]) {
  for (int i = 0; i < 8; ++i) {
    if (b[i] != static_cast<uint8_t>(i + 1)) return false;
  }
  return b[8] == 0;
}

int main() {
  using Clock = std::chrono::high_resolution_clock;

  auto t0 = Clock::now();
  solver3x3::ensureTablesBuilt();
  auto t1 = Clock::now();
  double buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

  // Verify exact reachable count & known diameters (3x3: 31 STM, 24 MTM)
  uint32_t reachableStm = 0, reachableMtm = 0;
  uint8_t maxStm = 0, maxMtm = 0;
  for (uint32_t i = 0; i < solver3x3::NUM_PERM_9; ++i) {
    if (solver3x3::g_distStm[i] != solver3x3::UNVISITED) {
      ++reachableStm;
      if (solver3x3::g_distStm[i] > maxStm) maxStm = solver3x3::g_distStm[i];
    }
    if (solver3x3::g_distMtm[i] != solver3x3::UNVISITED) {
      ++reachableMtm;
      if (solver3x3::g_distMtm[i] > maxMtm) maxMtm = solver3x3::g_distMtm[i];
    }
  }
  std::printf("3x3 BFS tables built in %.2f ms | reachable=%u | maxSTM=%u | maxMTM=%u\n",
              buildMs, reachableStm, maxStm, maxMtm);
  assert(reachableStm == 181440u);
  assert(reachableMtm == 181440u);
  assert(maxStm == 31u);
  assert(maxMtm == 24u);

  // Verify unsolvable board rejection
  uint8_t unsolvable[9] = {1, 2, 3, 4, 5, 6, 8, 7, 0};
  uint16_t out[MAX_OUTPUT_MOVES];
  SolveResult bad = solver3x3::solve(unsolvable, METRIC_STM, out);
  assert(bad.status == STATUS_INVALID);

  // Verify solved board -> 0 moves
  uint8_t solved[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
  SolveResult zero = solver3x3::solve(solved, METRIC_STM, out);
  assert(zero.status == STATUS_OK && zero.numInputs == 0 && zero.totalStm == 0);

  // Verify hardest 31-move 8-puzzle state: [8, 6, 7, 2, 5, 4, 3, 0, 1]
  uint8_t hard[9] = {8, 6, 7, 2, 5, 4, 3, 0, 1};
  SolveResult hardStm = solver3x3::solve(hard, METRIC_STM, out);
  assert(hardStm.status == STATUS_OK && hardStm.optimalStm == 31 && hardStm.numInputs == 31 && hardStm.totalStm == 31);
  SolveResult hardMtm = solver3x3::solve(hard, METRIC_MTM, out);
  assert(hardMtm.status == STATUS_OK && hardMtm.numInputs == hardMtm.optimalMtm && hardMtm.optimalMtm <= hardMtm.optimalStm);

  // Random test 10,000 solvable boards in both STM and MTM modes
  std::mt19937 rng(42);
  uint8_t board[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
  auto q0 = Clock::now();
  for (int trial = 0; trial < 10000; ++trial) {
    do {
      std::shuffle(board, board + 9, rng);
    } while (!isSolvable2D(board, 3));

    for (int metric : {METRIC_STM, METRIC_MTM}) {
      SolveResult r = solver3x3::solve(board, metric, out);
      assert(r.status == STATUS_OK);
      assert(r.optimalMtm <= r.optimalStm);

      uint8_t sim[9];
      uint32_t blank = 0;
      for (int i = 0; i < 9; ++i) {
        sim[i] = board[i];
        if (sim[i] == 0) blank = i;
      }
      int32_t simStm = 0;
      for (int32_t k = 0; k < r.numInputs; ++k) {
        int32_t d = solver3x3::applySlide3x3(sim, blank, out[k]);
        assert(d == 1 || (metric == METRIC_MTM && d == 2));
        blank = out[k];
        simStm += d;
      }
      assert(isSolved3x3(sim));
      assert(simStm == r.totalStm);
      if (metric == METRIC_STM) {
        assert(r.numInputs == r.optimalStm);
        assert(r.totalStm == r.optimalStm);
      } else {
        assert(r.numInputs == r.optimalMtm);
      }
    }
  }
  auto q1 = Clock::now();
  double avgUs = std::chrono::duration<double, std::micro>(q1 - q0).count() / 20000.0;
  std::printf("20,000 random 3x3 STM+MTM solves verified! Avg %.2f us/solve\n", avgUs);
  return 0;
}
