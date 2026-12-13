// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `brick_sort` (RTL module
// brick_sorting_engine).
//
// RTL:      benchmark/library/rtl/brick_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Architecture-level companion: the contract view is the ascending sort of the
// eight packed elements plus the odd/even transposition schedule the RTL
// implies (one full pass per cycle, N+1 passes).
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "brick_sort_params.h"

namespace cbb_sc {
namespace brick_sort {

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
struct BrickSortContractView {
  static std::uint64_t sort(std::uint64_t in_data) {
    std::uint64_t values[P::kN];
    for (int i = 0; i < P::kN; ++i) values[i] = P::element(in_data, i);
    std::sort(values, values + P::kN);
    return P::pack(values);
  }

  // One odd/even transposition pass: every pair is compared against the
  // pre-edge array and swapped in parallel.
  static void pass(std::uint64_t* array, bool odd_phase) {
    std::uint64_t next[P::kN];
    for (int i = 0; i < P::kN; ++i) next[i] = array[i];
    const int first = odd_phase ? 1 : 0;
    for (int p = first; p + 1 < P::kN; p += 2) {
      if (array[p] > array[p + 1]) {
        next[p] = array[p + 1];
        next[p + 1] = array[p];
      }
    }
    for (int i = 0; i < P::kN; ++i) array[i] = next[i];
  }

  // Architectural schedule view: mirrors the RTL FSM one cycle at a time.
  struct StepView {
    std::uint64_t state = P::kIdle;
    std::uint64_t pass_cnt = 0;
    std::uint64_t array[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t out_data = 0;
    bool done = false;

    void reset() {
      state = P::kIdle;
      pass_cnt = 0;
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
      std::uint64_t next_state = prev;
      switch (prev) {
        case P::kIdle: next_state = start ? P::kLoad : P::kIdle; break;
        case P::kLoad: next_state = P::kSort; break;
        case P::kSort:
          next_state = (pass_cnt == P::kN) ? P::kDone : P::kSort;
          break;
        case P::kDone: next_state = start ? P::kDone : P::kIdle; break;
        default: next_state = P::kIdle; break;
      }
      switch (prev) {
        case P::kIdle:
          done = false;
          pass_cnt = 0;
          break;
        case P::kLoad:
          for (int k = 0; k < P::kN; ++k) array[k] = P::element(in_data, k);
          pass_cnt = 0;
          break;
        case P::kSort:
          pass(array, (pass_cnt & 1u) != 0);
          pass_cnt = (pass_cnt + 1) & P::kPassMask;
          break;
        case P::kDone:
          done = true;
          out_data = P::pack(array);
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
class BrickSortArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(BrickSortArch);
  explicit BrickSortArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.out_data = BrickSortContractView<P>::sort(request.in_data);
      response.done = true;
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace brick_sort
}  // namespace cbb_sc
