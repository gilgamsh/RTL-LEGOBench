// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `bst_tree_construct`.
//
// RTL:      benchmark/library/rtl/bst_tree_construct.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Architecture-level companion: the contract view is the constructed BST
// (keys, child pointers, root) with the sentinel encoding, plus the schedule
// the RTL implies (one insert per LOAD/INSERT/TRAVERSE round).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "bst_tree_construct_params.h"

namespace cbb_sc {
namespace bst_tree_construct {

struct BstRequest {
  std::uint64_t data_in = 0;
};

struct BstResponse {
  std::uint64_t keys = 0;
  std::uint64_t left_child = 0;
  std::uint64_t right_child = 0;
  std::uint64_t root = 0;
  bool done = false;
  bool invalid = false;
};

inline std::ostream& operator<<(std::ostream& os, const BstRequest& request) {
  return os << "BstRequest{data_in=0x" << std::hex << request.data_in << std::dec
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const BstResponse& response) {
  return os << "BstResponse{root=" << response.root
            << ",done=" << response.done << ",invalid=" << response.invalid << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BstContractView {
  // In-order key sequence of the constructed tree (empty for an invalid input).
  static int sorted_keys(std::uint64_t keys, std::uint64_t left,
                         std::uint64_t right, std::uint64_t root,
                         std::uint64_t* out) {
    return P::inorder(keys, left, right, root, out);
  }

  // Architectural schedule view: mirrors the RTL FSM one cycle at a time.
  struct StepView {
    std::uint64_t state = P::kIdle;
    std::uint64_t data_copy = 0;
    std::uint64_t pending_key = 0;
    std::uint64_t input_index = 0;
    std::uint64_t next_free_node = 0;
    std::uint64_t current_node = 0;
    std::uint64_t root = P::kInvalidPtr;
    std::uint64_t keys = 0;
    std::uint64_t left = 0;
    std::uint64_t right = 0;
    bool done = false;
    bool invalid = false;

    void reset() {
      state = P::kIdle;
      data_copy = 0;
      pending_key = 0;
      input_index = 0;
      next_free_node = 0;
      current_node = 0;
      root = P::kInvalidPtr;
      keys = P::all_invalid_keys();
      left = P::all_invalid_children();
      right = P::all_invalid_children();
      done = false;
      invalid = false;
    }

    BstResponse step(bool rst, bool start, std::uint64_t data_in) {
      if (rst) {
        reset();
        return snapshot();
      }
      switch (state) {
        case P::kIdle:
          done = false;
          invalid = false;
          if (start) {
            data_copy = data_in & mask_of(P::kKeysBits);
            input_index = 0;
            next_free_node = 0;
            root = P::kInvalidPtr;
            keys = P::all_invalid_keys();
            left = P::all_invalid_children();
            right = P::all_invalid_children();
            state = P::invalid_input(data_in) ? P::kInvalid : P::kLoad;
          }
          break;
        case P::kLoad:
          if (input_index < static_cast<std::uint64_t>(P::kArraySize)) {
            pending_key = P::key(data_copy, static_cast<int>(input_index));
            input_index += 1;
            state = P::kInsert;
          } else {
            state = P::kComplete;
          }
          break;
        case P::kInsert:
          if (root == P::kInvalidPtr) {
            root = 0;
            keys = P::with_key(keys, 0, pending_key);
            next_free_node = 1;
            state = P::kLoad;
          } else {
            current_node = root;
            state = P::kTraverse;
          }
          break;
        case P::kTraverse: {
          const int node = static_cast<int>(current_node);
          if (pending_key < P::key(keys, node)) {
            if (P::child(left, node) == P::kInvalidPtr) {
              left = P::with_child(left, node, next_free_node);
              keys = P::with_key(keys, static_cast<int>(next_free_node), pending_key);
              next_free_node += 1;
              state = P::kLoad;
            } else {
              current_node = P::child(left, node);
            }
          } else {
            if (P::child(right, node) == P::kInvalidPtr) {
              right = P::with_child(right, node, next_free_node);
              keys = P::with_key(keys, static_cast<int>(next_free_node), pending_key);
              next_free_node += 1;
              state = P::kLoad;
            } else {
              current_node = P::child(right, node);
            }
          }
          break;
        }
        case P::kComplete:
          done = true;
          invalid = false;
          state = P::kIdle;
          break;
        case P::kInvalid:
          keys = P::all_invalid_keys();
          left = P::all_invalid_children();
          right = P::all_invalid_children();
          root = P::kInvalidPtr;
          done = true;
          invalid = true;
          state = P::kIdle;
          break;
        default:
          state = P::kIdle;
          break;
      }
      return snapshot();
    }

    BstResponse snapshot() const {
      BstResponse rsp;
      rsp.keys = keys;
      rsp.left_child = left;
      rsp.right_child = right;
      rsp.root = root;
      rsp.done = done;
      rsp.invalid = invalid;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BstTreeConstructArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<BstRequest> req{"req"};
  sc_core::sc_fifo_out<BstResponse> rsp{"rsp"};

  SC_HAS_PROCESS(BstTreeConstructArch);
  explicit BstTreeConstructArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const BstRequest request = req.read();
      typename BstContractView<P>::StepView view;
      view.reset();
      BstResponse response;
      for (int i = 0; i < 4 * P::kArraySize + 8; ++i) {
        response = view.step(false, i == 0, request.data_in);
        if (response.done) break;
      }
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace bst_tree_construct
}  // namespace cbb_sc
