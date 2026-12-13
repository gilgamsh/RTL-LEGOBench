// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `bubble_sort` (RTL module
// bubble_sorting_engine).
//
// RTL:      benchmark/library/rtl/bubble_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Architecture-level companion: the contract view is the ascending sort of the
// eight packed elements, plus the schedule the RTL implies (one compare-swap
// per cycle, N passes, so a fixed latency).
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "bubble_sort_params.h"

namespace cbb_sc {
namespace bubble_sort {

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
struct BubbleSortContractView {
  // Contract: ascending order, element 0 in the least-significant WIDTH bits.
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
    std::uint64_t array[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t out_data = 0;
    bool done = false;

    void reset() {
      state = P::kIdle;
      i = 0;
      j = 0;
      for (int k = 0; k < P::kN; ++k) array[k] = 0;
      out_data = 0;
      done = false;
    }

    SortResponse step(bool rst, bool start, std::uint64_t in_data) {
      if (rst) {
        reset();
        return snapshot();
      }
      const std::uint64_t prev_state = state;
      // Next-state logic (bubble_sorting_engine always @(*)).
      std::uint64_t next_state = prev_state;
      if (prev_state == P::kIdle) {
        if (start) next_state = P::kSorting;
      } else if (prev_state == P::kSorting) {
        if (i == P::kN - 1 && j == P::kN - 2) next_state = P::kDone;
      } else if (prev_state == P::kDone) {
        next_state = P::kIdle;
      } else {
        next_state = P::kIdle;
      }
      // Register updates, all from pre-edge values.
      const std::uint64_t val_j = array[j];
      const std::uint64_t val_j1 = array[(j + 1) % P::kN];
      if (prev_state == P::kIdle) {
        done = false;
        if (start) {
          for (int k = 0; k < P::kN; ++k) array[k] = P::element(in_data, k);
          i = 0;
          j = 0;
        }
      } else if (prev_state == P::kSorting) {
        if (val_j > val_j1) {
          array[j] = val_j1;
          array[(j + 1) % P::kN] = val_j;
        }
        if (j == P::kN - 2) {
          j = 0;
          i = (i + 1) & P::kIndexMask;
        } else {
          j = j + 1;
        }
      } else if (prev_state == P::kDone) {
        done = true;
        out_data = P::pack(array);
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
class BubbleSortArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(BubbleSortArch);
  explicit BubbleSortArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.out_data = BubbleSortContractView<P>::sort(request.in_data);
      response.done = true;
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace bubble_sort
}  // namespace cbb_sc
