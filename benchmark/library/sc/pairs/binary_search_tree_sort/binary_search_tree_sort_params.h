// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// binary_search_tree_sort pair. Source of truth:
// benchmark/library/contracts/binary_search_tree_algorithms_0014.json
// (DATA_WIDTH=16, ARRAY_SIZE=5, sentinels all ones, asynchronous active-high
// reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace binary_search_tree_sort {

struct Params {
  // DATA_WIDTH is 12 rather than the contract default 16 so that the
  // ARRAY_SIZE*DATA_WIDTH = 60-bit key bus fits in the 64-bit stimulus word
  // shared with the RTL co-simulation. The traversal is width independent.
  static constexpr int kDataWidth = 12;
  static constexpr int kArraySize = 5;
  static constexpr int kPtrWidth = clog2(kArraySize) + 1;  // 4
  static constexpr std::uint64_t kKeyMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrWidth);
  static constexpr std::uint64_t kInvalidKey = kKeyMask;
  static constexpr std::uint64_t kInvalidPtr = kPtrMask;
  static constexpr int kKeysBits = kArraySize * kDataWidth;
  static constexpr int kChildBits = kArraySize * kPtrWidth;

  // FSM states, mirroring binary_search_tree_sort.
  static constexpr std::uint64_t kIdle = 0;
  static constexpr std::uint64_t kInit = 1;
  static constexpr std::uint64_t kLeft = 2;
  static constexpr std::uint64_t kProcess = 3;
  static constexpr std::uint64_t kRight = 4;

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
  // In-order traversal of the tree (the contract's ascending order). The depth
  // bound makes a malformed (cyclic) tree terminate and report invalid, which
  // is what the RTL's bounded stack does.
  static int inorder(std::uint64_t keys, std::uint64_t left, std::uint64_t right,
                     std::uint64_t node, std::uint64_t* out, int depth = 0) {
    if (node == kInvalidPtr || node >= static_cast<std::uint64_t>(kArraySize))
      return 0;
    if (depth > kArraySize) return -1;  // cycle
    const int n_left =
        inorder(keys, left, right, child(left, static_cast<int>(node)), out, depth + 1);
    if (n_left < 0) return -1;
    int n = n_left;
    out[n++] = key(keys, static_cast<int>(node));
    const int n_right = inorder(keys, left, right,
                                child(right, static_cast<int>(node)), out + n,
                                depth + 1);
    if (n_right < 0) return -1;
    return n + n_right;
  }
};

}  // namespace binary_search_tree_sort
}  // namespace cbb_sc
