// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `column_selector`.
//
// RTL:      benchmark/library/rtl/column_selector.sv
// Contract: benchmark/library/contracts/event_storing_0001.json (this module is
//           the second entry in that file's `modules` array)
//
// `column_selector` is purely combinational, so M_A and M_P compute the same
// function and differ only in interface: M_A is transactional, M_P signal-level.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "column_selector_params.h"

namespace cbb_sc {
namespace column_selector {

struct SelectRequest {
  std::uint64_t data = 0;
  std::uint64_t col_sel = 0;
};

struct SelectResponse {
  std::uint64_t data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const SelectRequest& request) {
  return os << "SelectRequest{data=0x" << std::hex << request.data
            << ",col_sel=" << request.col_sel << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SelectResponse& response) {
  return os << "SelectResponse{data=0x" << std::hex << response.data << std::dec << "}";
}

template <typename P = Params>
struct ColumnSelectorContractView {
  static SelectResponse apply(const SelectRequest& request) {
    SelectResponse response;
    // Contract: MSB-first packed words; the RTL slices
    // `i_data[(NBW_STR*NS_COLS)-i*NBW_STR-1 -: NBW_STR]`, i.e. word 0 is the
    // most significant. An out-of-range i_col_sel is masked to the index width,
    // matching the RTL's array index.
    const int index = static_cast<int>(request.col_sel & mask_of(P::kSelectBits));
    const int shift = P::kWordBits * (P::kColumns - 1 - index);
    response.data = (request.data >> shift) & P::kWordMask;
    return response;
  }
};

template <typename P = Params>
class ColumnSelectorArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SelectRequest> req{"req"};
  sc_core::sc_fifo_out<SelectResponse> rsp{"rsp"};

  // Combinational: no pipeline latency.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(ColumnSelectorArch);
  explicit ColumnSelectorArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      rsp.write(ColumnSelectorContractView<P>::apply(req.read()));
    }
  }
};

}  // namespace column_selector
}  // namespace cbb_sc
