// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `binary_search_tree_sort_construct`.
//
// RTL:      benchmark/library/rtl/binary_search_tree_sort_construct.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Architecture-level companion: the contract view is "build a BST from the
// packed input order, then emit its in-order traversal", i.e. the ascending
// sort of the input, exposed untimed.
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "binary_search_tree_sort_construct_params.h"

namespace cbb_sc {
namespace binary_search_tree_sort_construct {

struct SortRequest {
  std::uint64_t data_in = 0;
};

struct SortResponse {
  std::uint64_t sorted_out = 0;
  bool done = false;
};

inline std::ostream& operator<<(std::ostream& os, const SortRequest& request) {
  return os << "SortRequest{data_in=0x" << std::hex << request.data_in << std::dec
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SortResponse& response) {
  return os << "SortResponse{sorted_out=0x" << std::hex << response.sorted_out
            << std::dec << ",done=" << response.done << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BstSortContractView {
  // Contract: ascending order, element i occupying bits [i*WIDTH +: WIDTH].
  static std::uint64_t sort(std::uint64_t data_in) {
    std::uint64_t values[P::kArraySize];
    for (int i = 0; i < P::kArraySize; ++i) values[i] = P::key(data_in, i);
    std::sort(values, values + P::kArraySize);
    std::uint64_t out = 0;
    for (int i = 0; i < P::kArraySize; ++i) out = P::with_key(out, i, values[i]);
    return out;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BstSortArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  SC_HAS_PROCESS(BstSortArch);
  explicit BstSortArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.sorted_out = BstSortContractView<P>::sort(request.data_in);
      response.done = true;
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace binary_search_tree_sort_construct
}  // namespace cbb_sc
