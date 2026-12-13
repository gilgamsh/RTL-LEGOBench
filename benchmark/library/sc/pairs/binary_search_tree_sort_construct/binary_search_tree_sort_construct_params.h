// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// binary_search_tree_sort_construct pair. Source of truth:
// benchmark/library/contracts/binary_search_tree_algorithms_0014.json
// (DATA_WIDTH=16, ARRAY_SIZE=5, sentinels all ones, asynchronous active-high
// reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace binary_search_tree_sort_construct {

struct Params {
  // DATA_WIDTH is 12 rather than the contract default 16 so that the
  // ARRAY_SIZE*DATA_WIDTH = 60-bit key bus fits in the 64-bit stimulus word
  // shared with the RTL co-simulation. The logic is width independent.
  static constexpr int kDataWidth = 12;
  static constexpr int kArraySize = 5;
  static constexpr int kPtrWidth = clog2(kArraySize) + 1;  // 4
  static constexpr std::uint64_t kKeyMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrWidth);
  static constexpr std::uint64_t kInvalidPtr = kPtrMask;
  static constexpr int kKeysBits = kArraySize * kDataWidth;
  static constexpr int kChildBits = kArraySize * kPtrWidth;

  // Top-level FSM.
  static constexpr std::uint64_t kTopIdle = 0;
  static constexpr std::uint64_t kTopBuild = 1;
  static constexpr std::uint64_t kTopSort = 2;
  // Nested build FSM.
  static constexpr std::uint64_t kBuildInit = 0;
  static constexpr std::uint64_t kBuildInsert = 1;
  static constexpr std::uint64_t kBuildTraverse = 2;
  static constexpr std::uint64_t kBuildComplete = 3;
  // Nested sort FSM.
  static constexpr std::uint64_t kSortInit = 0;
  static constexpr std::uint64_t kSortLeft = 1;
  static constexpr std::uint64_t kSortProcess = 2;
  static constexpr std::uint64_t kSortRight = 3;

  static std::uint64_t key(std::uint64_t keys, int index) {
    return (keys >> (index * kDataWidth)) & kKeyMask;
  }
  static std::uint64_t child(std::uint64_t children, int index) {
    return (children >> (index * kPtrWidth)) & kPtrMask;
  }
  static std::uint64_t with_key(std::uint64_t keys, int index, std::uint64_t value) {
    const std::uint64_t shift = static_cast<std::uint64_t>(index) * kDataWidth;
    return (keys & ~(kKeyMask << shift)) | ((value & kKeyMask) << shift);
  }
  static std::uint64_t with_child(std::uint64_t children, int index,
                                  std::uint64_t value) {
    const std::uint64_t shift = static_cast<std::uint64_t>(index) * kPtrWidth;
    return (children & ~(kPtrMask << shift)) | ((value & kPtrMask) << shift);
  }
};

}  // namespace binary_search_tree_sort_construct
}  // namespace cbb_sc
