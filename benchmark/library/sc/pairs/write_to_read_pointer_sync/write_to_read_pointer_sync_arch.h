// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `write_to_read_pointer_sync`.
//
// RTL:      benchmark/library/rtl/write_to_read_pointer_sync.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view: a two-stage delay line carrying the Gray-coded write
// pointer across into the write clock domain. Asynchronous active-low reset
// clears both stages.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "write_to_read_pointer_sync_params.h"

namespace cbb_sc {
namespace write_to_read_pointer_sync {

struct PtrSyncRequest {
  bool rd_rst_n = false;
  std::uint64_t wr_grey_addr = 0;
};

struct PtrSyncResponse {
  std::uint64_t wr_ptr_sync = 0;
};

inline std::ostream& operator<<(std::ostream& os, const PtrSyncRequest& request) {
  return os << "PtrSyncRequest{rd_rst_n=" << request.rd_rst_n << ",wr_grey_addr=0x"
            << std::hex << request.wr_grey_addr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const PtrSyncResponse& response) {
  return os << "PtrSyncResponse{wr_ptr_sync=0x" << std::hex << response.wr_ptr_sync
            << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct WriteToReadPointerSyncContractView {
  std::array<std::uint64_t, P::kLatency> pipe{};

  PtrSyncResponse apply(const PtrSyncRequest& request) {
    if (!request.rd_rst_n) {
      pipe.fill(0);
    } else {
      for (int i = P::kLatency - 1; i > 0; --i) {
        pipe[static_cast<std::size_t>(i)] = pipe[static_cast<std::size_t>(i - 1)];
      }
      pipe[0] = request.wr_grey_addr & P::kPtrMask;
    }
    PtrSyncResponse response;
    response.wr_ptr_sync = pipe[static_cast<std::size_t>(P::kLatency - 1)];
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class WriteToReadPointerSyncArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<PtrSyncRequest> req{"req"};
  sc_core::sc_fifo_out<PtrSyncResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(WriteToReadPointerSyncArch);
  explicit WriteToReadPointerSyncArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    WriteToReadPointerSyncContractView<P> view;
    while (true) {
      const PtrSyncRequest request = req.read();
      const PtrSyncResponse response = view.apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace write_to_read_pointer_sync
}  // namespace cbb_sc
