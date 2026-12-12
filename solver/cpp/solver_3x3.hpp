#pragma once

#include "common.hpp"

namespace puzzle {
namespace solver3x3 {

constexpr uint32_t NUM_PERM_9 = 362880u;      // 9!
constexpr uint32_t NUM_REACHABLE_9 = 181440u; // 9! / 2
constexpr uint8_t  UNVISITED = 0xFFu;

constexpr uint32_t FACT9[9] = {
  40320u, 5040u, 720u, 120u, 24u, 6u, 2u, 1u, 1u
};

// Static linear-memory tables (.bss — 0 bytes in .wasm binary, ~2.1 MB RAM total)
inline uint8_t  g_distStm[NUM_PERM_9];
inline uint8_t  g_distMtm[NUM_PERM_9];
inline uint64_t g_bfsQueue[NUM_REACHABLE_9];
inline bool     g_tablesReady = false;

inline uint32_t rank9(const uint8_t b[9]) {
  uint32_t rank = 0;
  uint32_t used = 0;
  for (uint32_t i = 0; i < 8; ++i) {
    const uint32_t v = b[i];
    const uint32_t smallerUsed = static_cast<uint32_t>(__builtin_popcount(used & ((1u << v) - 1u)));
    rank += (v - smallerUsed) * FACT9[i];
    used |= (1u << v);
  }
  return rank;
}

inline uint64_t pack9(const uint8_t b[9], uint32_t blankIdx) {
  uint64_t s = static_cast<uint64_t>(blankIdx) << 36;
  for (uint32_t i = 0; i < 9; ++i) {
    s |= static_cast<uint64_t>(b[i]) << (i * 4u);
  }
  return s;
}

inline uint32_t unpack9(uint64_t s, uint8_t b[9]) {
  for (uint32_t i = 0; i < 9; ++i) {
    b[i] = static_cast<uint8_t>((s >> (i * 4u)) & 0xFu);
  }
  return static_cast<uint32_t>((s >> 36) & 0xFu);
}

// Applies a 1-tile or 2-tile aligned slide on a 3x3 board. Returns STM distance (1 or 2), or 0 if invalid.
inline int32_t applySlide3x3(uint8_t b[9], uint32_t blankIdx, uint32_t targetIdx) {
  const int32_t br = static_cast<int32_t>(blankIdx / 3u);
  const int32_t bc = static_cast<int32_t>(blankIdx % 3u);
  const int32_t tr = static_cast<int32_t>(targetIdx / 3u);
  const int32_t tc = static_cast<int32_t>(targetIdx % 3u);

  if (br == tr && bc != tc) {
    const int32_t dist = tc > bc ? (tc - bc) : (bc - tc);
    const int32_t step = tc > bc ? 1 : -1;
    for (int32_t k = 0; k < dist; ++k) {
      b[br * 3 + (bc + k * step)] = b[br * 3 + (bc + (k + 1) * step)];
    }
    b[targetIdx] = 0;
    return dist;
  }
  if (bc == tc && br != tr) {
    const int32_t dist = tr > br ? (tr - br) : (br - tr);
    const int32_t step = tr > br ? 1 : -1;
    for (int32_t k = 0; k < dist; ++k) {
      b[(br + k * step) * 3 + bc] = b[(br + (k + 1) * step) * 3 + bc];
    }
    b[targetIdx] = 0;
    return dist;
  }
  return 0;
}

// Enumerates valid tapped cell indices from a blank position on 3x3.
// If allowMulti == false: up to 4 adjacent (STM=1) moves.
// If allowMulti == true:  exactly 4 aligned moves (2 in same row + 2 in same col, STM=1 or 2).
inline uint32_t getMoves3x3(uint32_t blankIdx, bool allowMulti, uint32_t outMoves[4]) {
  const uint32_t br = blankIdx / 3u;
  const uint32_t bc = blankIdx % 3u;
  uint32_t count = 0;

  if (!allowMulti) {
    if (br > 0) outMoves[count++] = (br - 1u) * 3u + bc;
    if (br < 2) outMoves[count++] = (br + 1u) * 3u + bc;
    if (bc > 0) outMoves[count++] = br * 3u + (bc - 1u);
    if (bc < 2) outMoves[count++] = br * 3u + (bc + 1u);
  } else {
    for (uint32_t r = 0; r < 3u; ++r) {
      if (r != br) outMoves[count++] = r * 3u + bc;
    }
    for (uint32_t c = 0; c < 3u; ++c) {
      if (c != bc) outMoves[count++] = br * 3u + c;
    }
  }
  return count;
}

inline void buildBfsTable(uint8_t distTable[NUM_PERM_9], bool allowMulti) {
  for (uint32_t i = 0; i < NUM_PERM_9; ++i) {
    distTable[i] = UNVISITED;
  }

  const uint8_t solved[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
  const uint32_t solvedRank = rank9(solved);
  distTable[solvedRank] = 0;

  uint32_t head = 0;
  uint32_t tail = 0;
  g_bfsQueue[tail++] = pack9(solved, 8u);

  uint8_t cur[9];
  uint8_t nxt[9];
  uint32_t moves[4];

  while (head < tail) {
    const uint64_t packed = g_bfsQueue[head++];
    const uint32_t blankIdx = unpack9(packed, cur);
    const uint32_t curRank = rank9(cur);
    const uint8_t nextDist = static_cast<uint8_t>(distTable[curRank] + 1u);

    const uint32_t mCount = getMoves3x3(blankIdx, allowMulti, moves);
    for (uint32_t m = 0; m < mCount; ++m) {
      for (uint32_t i = 0; i < 9; ++i) nxt[i] = cur[i];
      const uint32_t target = moves[m];
      applySlide3x3(nxt, blankIdx, target);
      const uint32_t r = rank9(nxt);
      if (distTable[r] == UNVISITED) {
        distTable[r] = nextDist;
        g_bfsQueue[tail++] = pack9(nxt, target);
      }
    }
  }
}

inline void ensureTablesBuilt() {
  if (g_tablesReady) return;
  buildBfsTable(g_distStm, false);
  buildBfsTable(g_distMtm, true);
  g_tablesReady = true;
}

inline SolveResult solve(const uint8_t board[9], int32_t metric, uint16_t* outMoves) {
  SolveResult res{STATUS_INVALID, 0, 0, -1, -1, 0};
  if (!isSolvable2D(board, 3)) {
    return res;
  }

  ensureTablesBuilt();

  uint8_t cur[9];
  uint32_t blankIdx = 0;
  for (uint32_t i = 0; i < 9; ++i) {
    cur[i] = board[i];
    if (cur[i] == 0) blankIdx = i;
  }

  uint32_t curRank = rank9(cur);
  const uint8_t optStm = g_distStm[curRank];
  const uint8_t optMtm = g_distMtm[curRank];
  if (optStm == UNVISITED || optMtm == UNVISITED) {
    return res;
  }

  const bool useMtm = (metric == METRIC_MTM);
  const uint8_t* primaryDist = useMtm ? g_distMtm : g_distStm;
  const uint8_t* tieDist = useMtm ? g_distStm : g_distMtm;

  int32_t numInputs = 0;
  int32_t totalStm = 0;
  int32_t stepsChecked = 0;

  uint8_t cand[9];
  uint32_t moves[4];

  while (primaryDist[curRank] > 0) {
    if (static_cast<uint32_t>(numInputs) >= MAX_OUTPUT_MOVES) {
      res.status = STATUS_OVERFLOW;
      return res;
    }

    const uint8_t wantDist = static_cast<uint8_t>(primaryDist[curRank] - 1u);
    const uint32_t mCount = getMoves3x3(blankIdx, useMtm, moves);

    uint32_t bestTarget = 0xFFFFFFFFu;
    uint8_t  bestTie = 0xFFu;
    int32_t  bestSlideDist = 0;

    for (uint32_t m = 0; m < mCount; ++m) {
      for (uint32_t i = 0; i < 9; ++i) cand[i] = cur[i];
      const uint32_t target = moves[m];
      const int32_t slideDist = applySlide3x3(cand, blankIdx, target);
      const uint32_t r = rank9(cand);
      ++stepsChecked;

      if (primaryDist[r] == wantDist) {
        const uint8_t tie = tieDist[r];
        if (bestTarget == 0xFFFFFFFFu || tie < bestTie) {
          bestTarget = target;
          bestTie = tie;
          bestSlideDist = slideDist;
        }
      }
    }

    if (bestTarget == 0xFFFFFFFFu) {
      res.status = STATUS_INVALID;
      return res;
    }

    applySlide3x3(cur, blankIdx, bestTarget);
    blankIdx = bestTarget;
    curRank = rank9(cur);
    outMoves[numInputs++] = static_cast<uint16_t>(bestTarget);
    totalStm += bestSlideDist;
  }

  res.status = STATUS_OK;
  res.numInputs = numInputs;
  res.totalStm = totalStm;
  res.optimalStm = static_cast<int32_t>(optStm);
  res.optimalMtm = static_cast<int32_t>(optMtm);
  res.nodes = stepsChecked;
  return res;
}

} // namespace solver3x3
} // namespace puzzle
