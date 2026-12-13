// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `wptr_full`.
//
// RTL:      benchmark/library/rtl/wptr_full.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view of the GRAYSTYLE2 write side: the binary write
// pointer advances only on (i_wr_en && !o_fifo_full), the Gray form comes from
// the *next* binary value, and full is that next Gray value compared against
// the synchronized read pointer with the top two Gray bits inverted. The
// inverted top bits are what distinguishes "full" from "empty" at equal
// addresses.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "wptr_full_params.h"

namespace cbb_sc {
namespace wptr_full {

struct WptrRequest {
  bool wr_rst_n = false;
  bool wr_en = false;
  std::uint64_t rd_ptr_sync = 0;
};

struct WptrResponse {
  bool fifo_full = false;
  std::uint64_t wr_bin_addr = 0;
  std::uint64_t wr_grey_addr = 0;
};

inline std::ostream& operator<<(std::ostream& os, const WptrRequest& request) {
  return os << "WptrRequest{wr_rst_n=" << request.wr_rst_n << ",wr_en=" << request.wr_en
            << ",rd_ptr_sync=0x" << std::hex << request.rd_ptr_sync << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const WptrResponse& response) {
  return os << "WptrResponse{full=" << response.fifo_full << ",bin=0x" << std::hex
            << response.wr_bin_addr << ",grey=0x" << response.wr_grey_addr << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct WptrFullContractView {
  std::uint64_t bin_ptr = 0;
  std::uint64_t grey_ptr = 0;
  bool full = false;

  WptrResponse apply(const WptrRequest& request) {
    if (!request.wr_rst_n) {
      bin_ptr = 0;
      grey_ptr = 0;
      full = false;
      return snapshot();
    }
    const std::uint64_t next_bin =
        (bin_ptr + ((request.wr_en && !full) ? 1u : 0u)) & P::kPtrMask;
    const std::uint64_t next_grey = bin_to_gray(next_bin);
    const std::uint64_t target =
        (request.rd_ptr_sync & P::kPtrMask) ^ P::kFullMask;
    const bool next_full = next_grey == target;
    bin_ptr = next_bin;
    grey_ptr = next_grey;
    full = next_full;
    return snapshot();
  }

 private:
  WptrResponse snapshot() const {
    WptrResponse response;
    response.fifo_full = full;
    response.wr_bin_addr = bin_ptr & P::kAddrMask;
    response.wr_grey_addr = grey_ptr;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class WptrFullArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<WptrRequest> req{"req"};
  sc_core::sc_fifo_out<WptrResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(WptrFullArch);
  explicit WptrFullArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    WptrFullContractView<P> view;
    while (true) {
      const WptrRequest request = req.read();
      const WptrResponse response = view.apply(request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace wptr_full
}  // namespace cbb_sc
