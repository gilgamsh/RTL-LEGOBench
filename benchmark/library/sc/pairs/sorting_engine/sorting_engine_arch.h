// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `sorting_engine`.
//
// RTL:      benchmark/library/rtl/sorting_engine.sv
// Contract: benchmark/library/contracts/sorter_0016.json
//
// Architecture-level companion: the contract view is the ascending sort of the
// eight packed elements plus the fixed merge-network schedule the RTL implies
// (one compare-swap stage, two 4-element merges and one 8-element merge).
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "sorting_engine_params.h"

namespace cbb_sc {
namespace sorting_engine {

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
struct SortingEngineContractView {
  static std::uint64_t sort(std::uint64_t in_data) {
    std::uint64_t values[P::kN];
    for (int i = 0; i < P::kN; ++i) values[i] = P::element(in_data, i);
    std::sort(values, values + P::kN);
    return P::pack(values);
  }

  // One merge step: pick the smaller of the two sub-array heads, exactly like
  // the RTL's if/else-if/else-if chain (an exhausted sub-array contributes
  // nothing).
  struct MergeCursor {
    std::uint64_t ptr1 = 0;
    std::uint64_t ptr2 = 0;
    bool take1 = false;
    bool take2 = false;
    std::uint64_t value = 0;
  };

  static MergeCursor merge_step(std::uint64_t ptr1, std::uint64_t ptr2,
                                std::uint64_t len1, std::uint64_t len2,
                                const std::uint64_t* array1,
                                const std::uint64_t* array2) {
    MergeCursor cur;
    cur.ptr1 = ptr1;
    cur.ptr2 = ptr2;
    if (ptr1 < len1 && ptr2 < len2) {
      if (array1[ptr1] <= array2[ptr2]) {
        cur.value = array1[ptr1];
        cur.take1 = true;
      } else {
        cur.value = array2[ptr2];
        cur.take2 = true;
      }
    } else if (ptr1 < len1) {
      cur.value = array1[ptr1];
      cur.take1 = true;
    } else if (ptr2 < len2) {
      cur.value = array2[ptr2];
      cur.take2 = true;
    }
    return cur;
  }

  // Architectural schedule view: mirrors the RTL FSM one cycle at a time.
  struct StepView {
    std::uint64_t state = P::kIdle;
    std::uint64_t merge_count = 0;
    std::uint64_t ptr1 = 0;
    std::uint64_t ptr2 = 0;
    std::uint64_t stage0[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t sorted_pairs[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t merge4_right[4] = {0, 0, 0, 0};
    std::uint64_t merge4_left[4] = {0, 0, 0, 0};
    std::uint64_t final_sorted[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint64_t out_data = 0;
    bool done = false;

    void reset() {
      // The RTL reset does not clear the data arrays.
      state = P::kIdle;
      done = false;
      out_data = 0;
      merge_count = 0;
      ptr1 = 0;
      ptr2 = 0;
    }

    SortResponse step(bool rst, bool start, std::uint64_t in_data) {
      if (rst) {
        reset();
        return snapshot();
      }
      const std::uint64_t prev = state;
      switch (prev) {
        case P::kIdle:
          done = false;
          if (start) state = P::kLoad;
          break;
        case P::kLoad:
          for (int i = 0; i < P::kN; ++i) stage0[i] = P::element(in_data, i);
          state = P::kSortPairs;
          break;
        case P::kSortPairs:
          for (int p = 0; p < P::kN; p += 2) {
            if (stage0[p] <= stage0[p + 1]) {
              sorted_pairs[p] = stage0[p];
              sorted_pairs[p + 1] = stage0[p + 1];
            } else {
              sorted_pairs[p] = stage0[p + 1];
              sorted_pairs[p + 1] = stage0[p];
            }
          }
          ptr1 = 0;
          ptr2 = 0;
          merge_count = 0;
          state = P::kMerge21;
          break;
        case P::kMerge21: {
          MergeCursor cur = merge_step(ptr1, ptr2, 2, 2, &sorted_pairs[0],
                                       &sorted_pairs[2]);
          if (cur.take1 || cur.take2) merge4_right[merge_count] = cur.value;
          if (cur.take1) ptr1 = (ptr1 + 1) & P::kPtrMask;
          if (cur.take2) ptr2 = (ptr2 + 1) & P::kPtrMask;
          if (merge_count == 3) {
            merge_count = 0;
            ptr1 = 0;
            ptr2 = 0;
            state = P::kMerge22;
          } else {
            merge_count = (merge_count + 1) & P::kCountMask;
          }
          break;
        }
        case P::kMerge22: {
          MergeCursor cur = merge_step(ptr1, ptr2, 2, 2, &sorted_pairs[4],
                                       &sorted_pairs[6]);
          if (cur.take1 || cur.take2) merge4_left[merge_count] = cur.value;
          if (cur.take1) ptr1 = (ptr1 + 1) & P::kPtrMask;
          if (cur.take2) ptr2 = (ptr2 + 1) & P::kPtrMask;
          if (merge_count == 3) {
            merge_count = 0;
            ptr1 = 0;
            ptr2 = 0;
            state = P::kMerge4;
          } else {
            merge_count = (merge_count + 1) & P::kCountMask;
          }
          break;
        }
        case P::kMerge4: {
          MergeCursor cur =
              merge_step(ptr1, ptr2, 4, 4, merge4_right, merge4_left);
          if (cur.take1 || cur.take2) final_sorted[merge_count] = cur.value;
          if (cur.take1) ptr1 = (ptr1 + 1) & P::kPtrMask;
          if (cur.take2) ptr2 = (ptr2 + 1) & P::kPtrMask;
          if (merge_count == 7) {
            merge_count = 0;
            state = P::kDone;
          } else {
            merge_count = (merge_count + 1) & P::kCountMask;
          }
          break;
        }
        case P::kDone:
          out_data = P::pack(final_sorted);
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
class SortingEngineArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SortRequest> req{"req"};
  sc_core::sc_fifo_out<SortResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(SortingEngineArch);
  explicit SortingEngineArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SortRequest request = req.read();
      SortResponse response;
      response.out_data = SortingEngineContractView<P>::sort(request.in_data);
      response.done = true;
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace sorting_engine
}  // namespace cbb_sc
