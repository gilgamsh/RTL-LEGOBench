// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `rptr_empty`.
//
// RTL:      benchmark/library/rtl/rptr_empty.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view of the GRAYSTYLE2 read side: the binary read pointer
// advances only on (i_rd_en && !o_fifo_empty), the Gray form is derived from the
// *next* binary value, and empty is the comparison of that next Gray value with
// the synchronized write pointer. Comparing the next value is what makes the
// flag one cycle early relative to the pointer.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rptr_empty_params.h"

namespace cbb_sc {
namespace rptr_empty {

struct RptrRequest {
  bool rd_rst_n = false;
  bool rd_en = false;
  std::uint64_t wr_ptr_sync = 0;
};

struct RptrResponse {
  bool fifo_empty = false;
  std::uint64_t rd_bin_addr = 0;
  std::uint64_t rd_grey_addr = 0;
};

inline std::ostream& operator<<(std::ostream& os, const RptrRequest& request) {
  return os << "RptrRequest{rd_rst_n=" << request.rd_rst_n << ",rd_en=" << request.rd_en
            << ",wr_ptr_sync=0x" << std::hex << request.wr_ptr_sync << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const RptrResponse& response) {
  return os << "RptrResponse{empty=" << response.fifo_empty << ",bin=0x" << std::hex
            << response.rd_bin_addr << ",grey=0x" << response.rd_grey_addr << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct RptrEmptyContractView {
  std::uint64_t bin_ptr = 0;
  std::uint64_t grey_ptr = 0;
  bool empty = true;

  RptrResponse apply(const RptrRequest& request) {
    if (!request.rd_rst_n) {
      bin_ptr = 0;
      grey_ptr = 0;
      empty = true;
      return snapshot();
    }
    const std::uint64_t next_bin =
        (bin_ptr + ((request.rd_en && !empty) ? 1u : 0u)) & P::kPtrMask;
    const std::uint64_t next_grey = bin_to_gray(next_bin);
    const bool next_empty = next_grey == (request.wr_ptr_sync & P::kPtrMask);
    bin_ptr = next_bin;
    grey_ptr = next_grey;
    empty = next_empty;
    return snapshot();
  }

 private:
  RptrResponse snapshot() const {
    RptrResponse response;
    response.fifo_empty = empty;
    response.rd_bin_addr = bin_ptr & P::kAddrMask;
    response.rd_grey_addr = grey_ptr;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RptrEmptyArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<RptrRequest> req{"req"};
  sc_core::sc_fifo_out<RptrResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(RptrEmptyArch);
  explicit RptrEmptyArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    RptrEmptyContractView<P> view;
    while (true) {
      const RptrRequest request = req.read();
      const RptrResponse response = view.apply(request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rptr_empty
}  // namespace cbb_sc
