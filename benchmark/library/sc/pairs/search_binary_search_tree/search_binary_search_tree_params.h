// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// search_binary_search_tree pair. Source of truth:
// benchmark/library/contracts/binary_search_tree_algorithms_0014.json
// (DATA_WIDTH=16, ARRAY_SIZE=5, sentinels all ones, invalid input = duplicate
// or all-ones key, asynchronous active-high reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace search_binary_search_tree {

struct Params {
  // DATA_WIDTH is 12 rather than the contract default 16 so that the
  // ARRAY_SIZE*DATA_WIDTH = 60-bit key bus fits in the 64-bit stimulus word
  // shared with the RTL co-simulation. The tree logic is width independent.
  static constexpr int kDataWidth = 12;
  static constexpr int kArraySize = 5;
  static constexpr int kPtrWidth = clog2(kArraySize) + 1;  // 4 for ARRAY_SIZE=5
  static constexpr std::uint64_t kKeyMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrWidth);
  static constexpr std::uint64_t kInvalidKey = kKeyMask;
  static constexpr std::uint64_t kInvalidPtr = kPtrMask;
  static constexpr int kKeysBits = kArraySize * kDataWidth;
  static constexpr int kChildBits = kArraySize * kPtrWidth;

  // The module is a busy/start handshake rather than a state machine; the
  // search walks the tree one node per cycle.
  static constexpr int kSearchCycles = kArraySize + 2;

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
  static std::uint64_t all_invalid_keys() {
    std::uint64_t keys = 0;
    for (int i = 0; i < kArraySize; ++i) keys = with_key(keys, i, kInvalidKey);
    return keys;
  }
  static std::uint64_t all_invalid_children() {
    std::uint64_t children = 0;
    for (int i = 0; i < kArraySize; ++i) children = with_child(children, i, kInvalidPtr);
    return children;
  }
  // inorder_rank(): the contract's zero-based in-order position of a key. The
  // RTL counts every occupied slot whose key is strictly smaller.
  static std::uint64_t inorder_rank(std::uint64_t search_key, std::uint64_t keys) {
    std::uint64_t count = 0;
    for (int i = 0; i < kArraySize; ++i) {
      const std::uint64_t k = key(keys, i);
      if (k != kInvalidKey && k < search_key) count += 1;
    }
    return count & kPtrMask;
  }
};

}  // namespace search_binary_search_tree
}  // namespace cbb_sc
