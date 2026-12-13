// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `binary_search_tree_sort`.
//
// RTL:      benchmark/library/rtl/binary_search_tree_sort.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Architecture-level companion: the contract view is the in-order traversal of
// the given tree packed into sorted_out, or an invalid report when the tree is
// empty. Implemented independently of the RTL's explicit stack FSM.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "binary_search_tree_sort_params.h"

namespace cbb_sc {
namespace binary_search_tree_sort {

struct SortRequest {
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

struct SortResponse {
  std::uint64_t sorted_out = 0;
  bool done = false;
  bool invalid = false;
};

inline std::ostream& operator<<(std::ostream& os, const SortRequest& request) {
  return os << "SortRequest{root=" << request.root << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SortResponse& response) {
  return os << "SortResponse{sorted_out=0x" << std::hex << response.sorted_out
            << std::dec << ",done=" << response.done
            << ",invalid=" << response.invalid << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BstSortTreeContractView {
  static SortResponse apply(const SortRequest& request) {
    SortResponse rsp;
    rsp.sorted_out = P::all_invalid_keys();
    if (request.root == P::kInvalidPtr ||
        request.root >= static_cast<std::uint64_t>(P::kArraySize)) {
      rsp.invalid = true;
      return rsp;
    }
    std::uint64_t values[P::kArraySize + 4] = {0};
    const int n = P::inorder(request.keys, request.left, request.right,
                             request.root, values);
    if (n < 0) {  // malformed tree (cycle): the RTL reports invalid
      rsp.invalid = true;
      return rsp;
    }
    std::uint64_t out = P::all_invalid_keys();
    for (int i = 0; i < n && i < P::kArraySize; ++i) {
      out = P::with_key(out, i, values[i]);
    }
    rsp.sorted_out = out;
    rsp.done = true;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BstSortTreeArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  SC_HAS_PROCESS(BstSortTreeArch);
  explicit BstSortTreeArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      const SortResponse response = BstSortTreeContractView<P>::apply(request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace binary_search_tree_sort
}  // namespace cbb_sc
