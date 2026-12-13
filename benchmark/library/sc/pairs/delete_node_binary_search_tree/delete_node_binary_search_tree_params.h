// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// delete_node_binary_search_tree pair. Source of truth:
// benchmark/library/contracts/binary_search_tree_algorithms_0014.json
// (DATA_WIDTH=16, ARRAY_SIZE=5, sentinels all ones, invalid input = duplicate
// or all-ones key, asynchronous active-high reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace delete_node_binary_search_tree {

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

  // The deletion is computed combinationally and registered on `start`.
  static constexpr int kLatency = 1;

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
  // ---- The RTL's combinational delete function (delete_node_... always @*) ----
  struct DelResult {
    std::uint64_t keys = 0;
    std::uint64_t left = 0;
    std::uint64_t right = 0;
    bool valid = false;
  };

  static DelResult delete_key(std::uint64_t keys, std::uint64_t left,
                              std::uint64_t right, std::uint64_t root,
                              std::uint64_t target) {
    std::uint64_t K[kArraySize], L[kArraySize], R[kArraySize];
    std::uint64_t nK[kArraySize], nL[kArraySize], nR[kArraySize];
    for (int i = 0; i < kArraySize; ++i) {
      K[i] = key(keys, i);
      L[i] = child(left, i);
      R[i] = child(right, i);
      nK[i] = K[i];
      nL[i] = L[i];
      nR[i] = R[i];
    }
    bool result_valid = false;
    std::int64_t current = static_cast<std::int64_t>(root & kPtrMask);
    std::int64_t parent = -1;
    std::int64_t node = -1;
    for (int step = 0; step < kArraySize; ++step) {
      if (node < 0 && current >= 0 && current < kArraySize &&
          K[current] != kInvalidKey) {
        if (K[current] == target) {
          node = current;
          result_valid = true;
        } else {
          parent = current;
          current = static_cast<std::int64_t>(
              (target < K[current]) ? L[current] : R[current]);
        }
      }
    }
    DelResult out;
    out.valid = result_valid;
    if (!result_valid) {
      // The RTL drives the unmodified inputs back out.
      out.keys = keys;
      out.left = left;
      out.right = right;
      return out;
    }
    const std::uint64_t left_node = nL[node];
    const std::uint64_t right_node = nR[node];
    if (left_node == kInvalidPtr && right_node == kInvalidPtr) {
      nK[node] = kInvalidKey;
      nL[node] = kInvalidPtr;
      nR[node] = kInvalidPtr;
      if (parent >= 0) {
        if (nL[parent] == static_cast<std::uint64_t>(node)) nL[parent] = kInvalidPtr;
        if (nR[parent] == static_cast<std::uint64_t>(node)) nR[parent] = kInvalidPtr;
      }
    } else if (left_node != kInvalidPtr && right_node == kInvalidPtr) {
      nK[node] = nK[left_node];
      nL[node] = nL[left_node];
      nR[node] = nR[left_node];
      nK[left_node] = kInvalidKey;
      nL[left_node] = kInvalidPtr;
      nR[left_node] = kInvalidPtr;
    } else if (left_node == kInvalidPtr && right_node != kInvalidPtr) {
      nK[node] = nK[right_node];
      nL[node] = nL[right_node];
      nR[node] = nR[right_node];
      nK[right_node] = kInvalidKey;
      nL[right_node] = kInvalidPtr;
      nR[right_node] = kInvalidPtr;
    } else {
      std::uint64_t successor = right_node;
      std::uint64_t successor_parent = static_cast<std::uint64_t>(node) & kPtrMask;
      for (int step = 0; step < kArraySize; ++step) {
        if (successor < static_cast<std::uint64_t>(kArraySize) &&
            nL[successor] != kInvalidPtr) {
          successor_parent = successor;
          successor = nL[successor];
        }
      }
      nK[node] = nK[successor];
      const std::uint64_t replacement = nR[successor];
      if (nL[successor_parent] == successor) {
        nL[successor_parent] = replacement;
      } else {
        nR[successor_parent] = replacement;
      }
      nK[successor] = kInvalidKey;
      nL[successor] = kInvalidPtr;
      nR[successor] = kInvalidPtr;
    }
    for (int i = 0; i < kArraySize; ++i) {
      out.keys = with_key(out.keys, i, nK[i]);
      out.left = with_child(out.left, i, nL[i]);
      out.right = with_child(out.right, i, nR[i]);
    }
    return out;
  }

  // In-order key sequence of a tree, used by the contract check.
  static int inorder(std::uint64_t keys, std::uint64_t left, std::uint64_t right,
                     std::uint64_t node, std::uint64_t* out) {
    if (node == kInvalidPtr || node >= static_cast<std::uint64_t>(kArraySize))
      return 0;
    int n = inorder(keys, left, right, child(left, static_cast<int>(node)), out);
    out[n++] = key(keys, static_cast<int>(node));
    n += inorder(keys, left, right, child(right, static_cast<int>(node)), out + n);
    return n;
  }
};

}  // namespace delete_node_binary_search_tree
}  // namespace cbb_sc
