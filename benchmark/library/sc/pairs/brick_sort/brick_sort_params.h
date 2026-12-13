// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the brick_sort pair.
// Source of truth: benchmark/library/contracts/sorter_0026.json
// (N=8, ascending, element i at in_data[i*WIDTH +: WIDTH], asynchronous
// active-high reset). RTL module: brick_sorting_engine.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace brick_sort {

struct Params {
  static constexpr int kN = 8;
  static constexpr int kWidth = 8;
  static constexpr std::uint64_t kElemMask = mask_of(kWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kN * kWidth);
  // pass_cnt is [$clog2(N+1)-1:0] wide in brick_sort.sv.
  static constexpr int kPassBits = clog2(kN + 1);
  static constexpr std::uint64_t kPassMask = mask_of(kPassBits);
  // FSM states, mirroring brick_sorting_engine.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kLoad = 1;
  static constexpr std::uint64_t kSort = 2;
  static constexpr std::uint64_t kDone = 3;
  // start edge + LOAD + (N+1) SORT cycles + the DONE edge.
  static constexpr int kLatency = 1 + 1 + (kN + 1);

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

}  // namespace brick_sort
}  // namespace cbb_sc
