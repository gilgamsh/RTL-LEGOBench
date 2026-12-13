// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the merge_sort pair.
// Source of truth: benchmark/library/contracts/sorter_0026.json
// (N=8, ascending, element i at in_data[i*WIDTH +: WIDTH], asynchronous
// active-high reset). RTL module: merge_sorting_engine.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace merge_sort {

struct Params {
  static constexpr int kN = 8;
  static constexpr int kWidth = 8;
  static constexpr std::uint64_t kElemMask = mask_of(kWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kN * kWidth);
  // ADDR_WIDTH = clog2(4*N) + 1 in merge_sort.sv.
  static constexpr int kAddrWidth = clog2(4 * kN) + 1;
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrWidth);
  // FSM states, mirroring merge_sorting_engine.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kLoad = 1;
  static constexpr std::uint64_t kSort = 2;
  static constexpr std::uint64_t kMerge = 3;
  static constexpr std::uint64_t kDone = 4;

  // start->done, measured against the frozen RTL schedule.
  static constexpr int kLatency = 37;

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

}  // namespace merge_sort
}  // namespace cbb_sc
