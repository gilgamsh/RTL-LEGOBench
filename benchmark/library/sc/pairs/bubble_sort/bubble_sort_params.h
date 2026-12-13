// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the bubble_sort pair.
// Source of truth: benchmark/library/contracts/sorter_0026.json
// (N=8, ascending, element i at in_data[i*WIDTH +: WIDTH], asynchronous
// active-high reset). RTL module: bubble_sorting_engine.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace bubble_sort {

struct Params {
  static constexpr int kN = 8;
  static constexpr int kWidth = 8;
  static constexpr std::uint64_t kElemMask = mask_of(kWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kN * kWidth);
  static constexpr int kIndexBits = clog2(kN);
  static constexpr std::uint64_t kIndexMask = mask_of(kIndexBits);
  // FSM states, mirroring bubble_sorting_engine.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kSorting = 1;
  static constexpr std::uint64_t kDone = 2;
  // One load edge plus N*(N-1) compare-swap edges; `done` is registered on the
  // following edge, so start->done is 1 + N*(N-1) = 57 cycles for N = 8.
  static constexpr int kLatency = 1 + kN * (kN - 1);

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

}  // namespace bubble_sort
}  // namespace cbb_sc
