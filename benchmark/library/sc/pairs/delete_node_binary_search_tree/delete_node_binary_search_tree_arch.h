// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `delete_node_binary_search_tree`.
//
// RTL:      benchmark/library/rtl/delete_node_binary_search_tree.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Architecture-level companion: the contract view is the delete relation on a
// BST (modified keys/child pointers plus complete_deletion/delete_invalid),
// exposed untimed. The relation is the RTL's combinational delete function, so
// its node-replacement choices are modelled as written.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "delete_node_binary_search_tree_params.h"

namespace cbb_sc {
namespace delete_node_binary_search_tree {

struct DeleteRequest {
  std::uint64_t delete_key = 0;
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

struct DeleteResponse {
  std::uint64_t modified_keys = 0;
  std::uint64_t modified_left = 0;
  std::uint64_t modified_right = 0;
  bool complete_deletion = false;
  bool delete_invalid = false;
};

inline std::ostream& operator<<(std::ostream& os, const DeleteRequest& request) {
  return os << "DeleteRequest{key=" << request.delete_key
            << ",root=" << request.root << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DeleteResponse& response) {
  return os << "DeleteResponse{complete=" << response.complete_deletion
            << ",invalid=" << response.delete_invalid << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct DeleteContractView {
  static DeleteResponse apply(const DeleteRequest& request) {
    const typename P::DelResult r = P::delete_key(
        request.keys, request.left, request.right, request.root, request.delete_key);
    DeleteResponse rsp;
    rsp.modified_keys = r.keys;
    rsp.modified_left = r.left;
    rsp.modified_right = r.right;
    rsp.complete_deletion = r.valid;
    rsp.delete_invalid = !r.valid;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DeleteNodeBstArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DeleteRequest> req{"req"};
  sc_core::sc_fifo_out<DeleteResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(DeleteNodeBstArch);
  explicit DeleteNodeBstArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const DeleteRequest request = req.read();
      const DeleteResponse response = DeleteContractView<P>::apply(request);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace delete_node_binary_search_tree
}  // namespace cbb_sc
