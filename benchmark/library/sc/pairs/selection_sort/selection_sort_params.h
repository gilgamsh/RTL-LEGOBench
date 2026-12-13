// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the selection_sort
// pair. Source of truth: benchmark/library/contracts/sorter_0026.json
// (N=8, ascending, element i at in_data[i*WIDTH +: WIDTH], asynchronous
// active-high reset). RTL module: selection_sorting_engine.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace selection_sort {

// IDLE (start) + LOAD, then for each i in 0..N-2: FIND + (N-1-i) CHECK cycles
// + SWAP + NEXT. The CHECK loop shortens as i grows, so the total is 51 for
// N = 8 (not (N-1)*(N+2)).
constexpr int latency_cycles(int n) {
  int total = 2;
  for (int i = 0; i < n - 1; ++i) {
    total += 1 + (n - 1 - i) + 1 + 1;  // FIND + CHECKs + SWAP + NEXT
  }
  return total;
}

struct Params {
  static constexpr int kN = 8;
  static constexpr int kWidth = 8;
  static constexpr std::uint64_t kElemMask = mask_of(kWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kN * kWidth);
  static constexpr int kIndexBits = clog2(kN);
  static constexpr std::uint64_t kIndexMask = mask_of(kIndexBits);
  // FSM states, mirroring selection_sorting_engine.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kLoad = 1;
  static constexpr std::uint64_t kFind = 2;
  static constexpr std::uint64_t kCheck = 3;
  static constexpr std::uint64_t kSwap = 4;
  static constexpr std::uint64_t kNext = 5;
  static constexpr std::uint64_t kDone = 6;
  static constexpr int kLatency = latency_cycles(kN);

  static std::uint64_t element(std::uint64_t data, int index) {
    return (data >> (index * kWidth)) & kElemMask;
  }
  static std::uint64_t pack(const std::uint64_t* values) {
    std::uint64_t data = 0;
    for (int i = 0; i < kN; ++i) {
      data |= (values[i] & kElemMask) << (i * kWidth);
    }
    return data;
  }
};

}  // namespace selection_sort
}  // namespace cbb_sc
