// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `search_binary_search_tree`.
//
// RTL:      benchmark/library/rtl/search_binary_search_tree.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Architecture-level companion: the contract view is a tree search returning
// the zero-based in-order rank of the found key, with the sentinel encoding for
// an invalid search.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "search_binary_search_tree_params.h"

namespace cbb_sc {
namespace search_binary_search_tree {

struct SearchRequest {
  std::uint64_t search_key = 0;
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

struct SearchResponse {
  std::uint64_t key_position = 0;
  bool complete_found = false;
  bool search_invalid = false;
};

inline std::ostream& operator<<(std::ostream& os, const SearchRequest& request) {
  return os << "SearchRequest{key=" << request.search_key
            << ",root=" << request.root << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SearchResponse& response) {
  return os << "SearchResponse{key_position=" << response.key_position
            << ",complete_found=" << response.complete_found
            << ",search_invalid=" << response.search_invalid << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SearchContractView {
  // Contract: a search for a key that is present reports its zero-based
  // in-order rank; a search that leaves the tree (or starts from a sentinel
  // root) reports invalid.
  static SearchResponse search(const SearchRequest& request) {
    SearchResponse rsp;
    std::uint64_t node = request.root;
    for (int step = 0; step < P::kArraySize; ++step) {
      if (node == P::kInvalidPtr || node >= static_cast<std::uint64_t>(P::kArraySize) ||
          P::key(request.keys, static_cast<int>(node)) == P::kInvalidKey) {
        rsp.search_invalid = true;
        rsp.key_position = P::kInvalidPtr;
        return rsp;
      }
      const std::uint64_t node_key = P::key(request.keys, static_cast<int>(node));
      if (node_key == request.search_key) {
        rsp.complete_found = true;
        rsp.key_position = P::inorder_rank(request.search_key, request.keys);
        return rsp;
      }
      node = (request.search_key < node_key)
                 ? P::child(request.left, static_cast<int>(node))
                 : P::child(request.right, static_cast<int>(node));
    }
    rsp.search_invalid = true;
    rsp.key_position = P::kInvalidPtr;
    return rsp;
  }

  // Architectural schedule view: mirrors the RTL busy/current/steps logic one
  // cycle at a time.
  struct StepView {
    bool busy = false;
    std::uint64_t current = P::kInvalidPtr;
    std::uint64_t steps = 0;
    std::uint64_t key_position = P::kInvalidPtr;
    bool complete_found = false;
    bool search_invalid = false;

    void reset() {
      busy = false;
      current = P::kInvalidPtr;
      steps = 0;
      key_position = P::kInvalidPtr;
      complete_found = false;
      search_invalid = false;
    }

    // Safe key read: the RTL indexes keys[] with the pointer, which is only
    // defined for an in-range pointer (the guards below run first).
    static std::uint64_t key_at(std::uint64_t keys, std::uint64_t index) {
      if (index >= static_cast<std::uint64_t>(P::kArraySize)) return P::kInvalidKey;
      return P::key(keys, static_cast<int>(index));
    }

    SearchResponse step(bool rst, const SearchRequest& request, bool start) {
      if (rst) {
        reset();
        return snapshot();
      }
      complete_found = false;
      search_invalid = false;
      if (!busy) {
        if (start) {
          key_position = P::kInvalidPtr;
          steps = 0;
          if (request.root == P::kInvalidPtr ||
              request.root >= static_cast<std::uint64_t>(P::kArraySize) ||
              key_at(request.keys, request.root) == P::kInvalidKey) {
            search_invalid = true;
          } else {
            current = request.root;
            busy = true;
          }
        }
      } else if (current == P::kInvalidPtr ||
                 current >= static_cast<std::uint64_t>(P::kArraySize) ||
                 steps >= static_cast<std::uint64_t>(P::kArraySize) ||
                 key_at(request.keys, current) == P::kInvalidKey) {
        busy = false;
        key_position = P::kInvalidPtr;
        search_invalid = true;
      } else if (key_at(request.keys, current) == request.search_key) {
        key_position = P::inorder_rank(request.search_key, request.keys);
        complete_found = true;
        busy = false;
      } else {
        steps += 1;
        if (request.search_key < key_at(request.keys, current)) {
          current = P::child(request.left, static_cast<int>(current));
        } else {
          current = P::child(request.right, static_cast<int>(current));
        }
      }
      return snapshot();
    }

    SearchResponse snapshot() const {
      SearchResponse rsp;
      rsp.key_position = key_position;
      rsp.complete_found = complete_found;
      rsp.search_invalid = search_invalid;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SearchBinarySearchTreeArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SearchRequest> req{"req"};
  sc_core::sc_fifo_out<SearchResponse> rsp{"rsp"};

  SC_HAS_PROCESS(SearchBinarySearchTreeArch);
  explicit SearchBinarySearchTreeArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SearchRequest request = req.read();
      const SearchResponse response = SearchContractView<P>::search(request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace search_binary_search_tree
}  // namespace cbb_sc
