// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the sorting_engine
// pair. Source of truth: benchmark/library/contracts/sorter_0016.json
// (WIDTH=8, element 0 in the least-significant WIDTH bits, ascending,
// asynchronous active-high reset, latency_cycles 20).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace sorting_engine {

struct Params {
  static constexpr int kN = 8;
  static constexpr int kWidth = 8;
  static constexpr std::uint64_t kElemMask = mask_of(kWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kN * kWidth);
  static constexpr int kPtrBits = 3;
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrBits);
  static constexpr int kCountBits = 4;
  static constexpr std::uint64_t kCountMask = mask_of(kCountBits);
  // FSM states, mirroring sorting_engine.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kLoad = 1;
  static constexpr std::uint64_t kSortPairs = 2;
  static constexpr std::uint64_t kMerge21 = 3;
  static constexpr std::uint64_t kMerge22 = 4;
  static constexpr std::uint64_t kMerge4 = 5;
  static constexpr std::uint64_t kDone = 6;
  static constexpr int kLatency = 19;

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

}  // namespace sorting_engine
}  // namespace cbb_sc
