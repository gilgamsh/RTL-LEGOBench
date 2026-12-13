// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `merge_sort` (RTL module
// merge_sorting_engine).
//
// RTL:      benchmark/library/rtl/merge_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Architecture-level companion: the contract view is the ascending sort of the
// eight packed elements plus the bottom-up merge schedule the RTL implies.
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "merge_sort_params.h"

namespace cbb_sc {
namespace merge_sort {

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
struct MergeSortContractView {
  static std::uint64_t sort(std::uint64_t in_data) {
    std::uint64_t values[P::kN];
    for (int i = 0; i < P::kN; ++i) values[i] = P::element(in_data, i);
    std::sort(values, values + P::kN);
    return P::pack(values);
  }

  // Architectural schedule view: mirrors the RTL FSM and its combinational
  // merge wires one cycle at a time.
  struct StepView {
    std::uint64_t state = P::kIdle;
    std::uint64_t base_idx = 0;
    std::uint64_t left_idx = 0;
    std::uint64_t right_idx = 0;
    std::uint64_t merge_idx = 0;
    std::uint64_t subarray_size = 1;
    std::uint64_t data_mem[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t tmp_merge[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t out_data = 0;
    bool done = false;

    // always @(*) merge wires.
    std::uint64_t left_end = 0;
    std::uint64_t right_end = 0;
    std::uint64_t l_addr = 0;
    std::uint64_t r_addr = 0;
    std::uint64_t left_val = 0;
    std::uint64_t right_val = 0;

    void reset() {
      state = P::kIdle;
      base_idx = 0;
      left_idx = 0;
      right_idx = 0;
      merge_idx = 0;
      subarray_size = 1;
      for (int k = 0; k < P::kN; ++k) {
        data_mem[k] = 0;
        tmp_merge[k] = 0;
      }
      out_data = 0;
      done = false;
      left_end = 0;
      right_end = 0;
      l_addr = 0;
      r_addr = 0;
      left_val = 0;
      right_val = 0;
    }

    void compute_comb() {
      if (state != P::kMerge) {
        left_end = 0;
        right_end = 0;
        l_addr = 0;
        r_addr = 0;
        left_val = 0;
        right_val = 0;
        return;
      }
      left_end = (base_idx + subarray_size - 1) & P::kAddrMask;
      right_end = (base_idx + ((subarray_size << 1) & P::kAddrMask) - 1) &
                  P::kAddrMask;
      if (left_end >= P::kN) left_end = P::kN - 1;
      if (right_end >= P::kN) right_end = P::kN - 1;
      l_addr = (base_idx + left_idx) & P::kAddrMask;
      r_addr = (base_idx + subarray_size + right_idx) & P::kAddrMask;
      left_val = ((l_addr <= left_end) && (l_addr < P::kN))
                     ? data_mem[l_addr]
                     : P::kElemMask;
      right_val = ((r_addr <= right_end) && (r_addr < P::kN))
                      ? data_mem[r_addr]
                      : P::kElemMask;
    }

    SortResponse step(bool rst, bool start, std::uint64_t in_data) {
      if (rst) {
        reset();
        return snapshot();
      }
      compute_comb();
      const std::uint64_t prev = state;
      switch (prev) {
        case P::kIdle:
          done = false;
          if (start) state = P::kLoad;
          break;
        case P::kLoad:
          for (int i = 0; i < P::kN; ++i) data_mem[i] = P::element(in_data, i);
          base_idx = 0;
          left_idx = 0;
          right_idx = 0;
          merge_idx = 0;
          subarray_size = 1;
          state = P::kSort;
          break;
        case P::kSort:
          if (subarray_size >= P::kN) {
            state = P::kDone;
          } else {
            base_idx = 0;
            merge_idx = 0;
            left_idx = 0;
            right_idx = 0;
            state = P::kMerge;
          }
          break;
        case P::kMerge:
          if (l_addr <= left_end && r_addr <= right_end) {
            if (left_val <= right_val) {
              tmp_merge[merge_idx] = left_val;
              left_idx = (left_idx + 1) & P::kAddrMask;
            } else {
              tmp_merge[merge_idx] = right_val;
              right_idx = (right_idx + 1) & P::kAddrMask;
            }
            merge_idx = (merge_idx + 1) & P::kAddrMask;
          } else if (l_addr <= left_end) {
            tmp_merge[merge_idx] = left_val;
            left_idx = (left_idx + 1) & P::kAddrMask;
            merge_idx = (merge_idx + 1) & P::kAddrMask;
          } else if (r_addr <= right_end) {
            tmp_merge[merge_idx] = right_val;
            right_idx = (right_idx + 1) & P::kAddrMask;
            merge_idx = (merge_idx + 1) & P::kAddrMask;
          } else {
            const std::uint64_t pre_base = base_idx;
            for (int k = 0; k < P::kN; ++k) {
              if (k < static_cast<int>(merge_idx) &&
                  k < static_cast<int>((subarray_size << 1) & P::kAddrMask) &&
                  (pre_base + static_cast<std::uint64_t>(k)) < P::kN) {
                data_mem[pre_base + static_cast<std::uint64_t>(k)] = tmp_merge[k];
              }
            }
            const std::uint64_t step_back = (subarray_size << 1) & P::kAddrMask;
            base_idx = (pre_base + step_back) & P::kAddrMask;
            left_idx = 0;
            right_idx = 0;
            merge_idx = 0;
            // The RTL tests the PRE-edge base_idx here.
            if ((pre_base + step_back) >= P::kN) {
              subarray_size = (subarray_size << 1) & P::kAddrMask;
              state = P::kSort;
            }
          }
          break;
        case P::kDone:
          out_data = P::pack(data_mem);
          done = true;
          state = P::kIdle;
          break;
        default:
          state = P::kIdle;
          break;
      }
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
class MergeSortArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  SC_HAS_PROCESS(MergeSortArch);
  explicit MergeSortArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.out_data = MergeSortContractView<P>::sort(request.in_data);
      response.done = true;
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace merge_sort
}  // namespace cbb_sc
