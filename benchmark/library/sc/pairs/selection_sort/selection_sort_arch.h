// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `selection_sort` (RTL module
// selection_sorting_engine).
//
// RTL:      benchmark/library/rtl/selection_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Architecture-level companion: the contract view is the ascending sort of the
// eight packed elements plus the schedule the RTL implies (one selection pass
// per FIND/CHECK/SWAP/NEXT round, so a fixed latency).
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "selection_sort_params.h"

namespace cbb_sc {
namespace selection_sort {

struct SortRequest {
  std::uint64_t in_data = 0;
};

struct SortResponse {
  std::uint64_t out_data = 0;
  bool done = false;
};

inline std::ostream& operator<<(std::ostream& os, const SortRequest& request) {
  return os << "SortRequest{in_data=0x" << std::hex << request.in_data << std::dec
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SortResponse& response) {
  return os << "SortResponse{out_data=0x" << std::hex << response.out_data
            << std::dec << ",done=" << response.done << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SelectionSortContractView {
  static std::uint64_t sort(std::uint64_t in_data) {
    std::uint64_t values[P::kN];
    for (int i = 0; i < P::kN; ++i) values[i] = P::element(in_data, i);
    std::sort(values, values + P::kN);
    return P::pack(values);
  }

  // Architectural schedule view: mirrors the RTL FSM one cycle at a time.
  struct StepView {
    std::uint64_t state = P::kIdle;
    std::uint64_t i = 0;
    std::uint64_t j = 0;
    std::uint64_t min_idx = 0;
    std::uint64_t min_val = 0;
    std::uint64_t array[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t out_data = 0;
    bool done = false;

    void reset() {
      state = P::kIdle;
      i = 0;
      j = 0;
      min_idx = 0;
      min_val = 0;
      for (int k = 0; k < P::kN; ++k) array[k] = 0;
      out_data = 0;
      done = false;
    }

    SortResponse step(bool rst, bool start, std::uint64_t in_data) {
      if (rst) {
        reset();
        return snapshot();
      }
      const std::uint64_t prev = state;
      // Next-state logic.
      std::uint64_t next_state = prev;
      switch (prev) {
        case P::kIdle: next_state = start ? P::kLoad : P::kIdle; break;
        case P::kLoad: next_state = P::kFind; break;
        case P::kFind: next_state = P::kCheck; break;
        case P::kCheck: next_state = (j == P::kN - 1) ? P::kSwap : P::kCheck; break;
        case P::kSwap: next_state = P::kNext; break;
        case P::kNext: next_state = (i == P::kN - 2) ? P::kDone : P::kFind; break;
        case P::kDone: next_state = P::kIdle; break;
        default: next_state = P::kIdle; break;
      }
      // done/out_data register (always block A).
      done = (prev == P::kDone);
      if (prev == P::kDone) out_data = P::pack(array);
      // array/counter registers (always block B), pre-edge values only.
      switch (prev) {
        case P::kLoad:
          for (int k = 0; k < P::kN; ++k) array[k] = P::element(in_data, k);
          i = 0;
          j = 0;
          min_idx = 0;
          min_val = 0;
          break;
        case P::kFind:
          j = (i + 1) & P::kIndexMask;
          min_idx = i;
          min_val = array[i];
          break;
        case P::kCheck:
          if (array[j] < min_val) {
            min_val = array[j];
            min_idx = j;
          }
          if (j < P::kN - 1) j = (j + 1) & P::kIndexMask;
          break;
        case P::kSwap:
          if (min_idx != i) {
            const std::uint64_t tmp = array[i];
            array[i] = array[min_idx];
            array[min_idx] = tmp;
          }
          break;
        case P::kNext:
          i = (i + 1) & P::kIndexMask;
          break;
        default:
          break;
      }
      state = next_state;
      return snapshot();
    }

    SortResponse snapshot() const {
      SortResponse rsp;
      rsp.out_data = out_data;
      rsp.done = done;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SelectionSortArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(SelectionSortArch);
  explicit SelectionSortArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.out_data = SelectionSortContractView<P>::sort(request.in_data);
      response.done = true;
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace selection_sort
}  // namespace cbb_sc
