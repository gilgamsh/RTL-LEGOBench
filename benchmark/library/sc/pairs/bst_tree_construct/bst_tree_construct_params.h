// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the bst_tree_construct
// pair. Source of truth:
// benchmark/library/contracts/binary_search_tree_algorithms_0014.json
// (DATA_WIDTH=16, ARRAY_SIZE=5, sentinels all ones, invalid input = duplicate
// or all-ones key, asynchronous active-high reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace bst_tree_construct {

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

  // FSM states, mirroring bst_tree_construct.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kLoad = 1;
  static constexpr std::uint64_t kInsert = 2;
  static constexpr std::uint64_t kTraverse = 3;
  static constexpr std::uint64_t kComplete = 4;
  static constexpr std::uint64_t kInvalid = 5;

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
  // invalid_input(): a duplicate key or an all-ones key (the X check is
  // unreachable with fully-driven inputs).
  static bool invalid_input(std::uint64_t data) {
    for (int i = 0; i < kArraySize; ++i) {
      if (key(data, i) == kInvalidKey) return true;
      for (int j = i + 1; j < kArraySize; ++j) {
        if (key(data, i) == key(data, j)) return true;
      }
    }
    return false;
  }
  // In-order traversal of the constructed tree, used by the contract check.
  static int inorder(std::uint64_t keys, std::uint64_t left, std::uint64_t right,
                     std::uint64_t node, std::uint64_t* out) {
    if (node == kInvalidPtr) return 0;
    int n = inorder(keys, left, right, child(left, static_cast<int>(node)), out);
    out[n++] = key(keys, static_cast<int>(node));
    n += inorder(keys, left, right, child(right, static_cast<int>(node)), out + n);
    return n;
  }
};

}  // namespace bst_tree_construct
}  // namespace cbb_sc
