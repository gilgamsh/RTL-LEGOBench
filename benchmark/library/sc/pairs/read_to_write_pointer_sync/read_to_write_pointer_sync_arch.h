// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `read_to_write_pointer_sync`.
//
// RTL:      benchmark/library/rtl/read_to_write_pointer_sync.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view: a two-stage delay line carrying the Gray-coded read
// pointer across into the write clock domain. Asynchronous active-low reset
// clears both stages.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "read_to_write_pointer_sync_params.h"

namespace cbb_sc {
namespace read_to_write_pointer_sync {

struct PtrSyncRequest {
  bool wr_rst_n = false;
  std::uint64_t rd_grey_addr = 0;
};

struct PtrSyncResponse {
  std::uint64_t rd_ptr_sync = 0;
};

inline std::ostream& operator<<(std::ostream& os, const PtrSyncRequest& request) {
  return os << "PtrSyncRequest{wr_rst_n=" << request.wr_rst_n << ",rd_grey_addr=0x"
            << std::hex << request.rd_grey_addr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const PtrSyncResponse& response) {
  return os << "PtrSyncResponse{rd_ptr_sync=0x" << std::hex << response.rd_ptr_sync
            << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct ReadToWritePointerSyncContractView {
  std::array<std::uint64_t, P::kLatency> pipe{};

  PtrSyncResponse apply(const PtrSyncRequest& request) {
    if (!request.wr_rst_n) {
      pipe.fill(0);
    } else {
      for (int i = P::kLatency - 1; i > 0; --i) {
        pipe[static_cast<std::size_t>(i)] = pipe[static_cast<std::size_t>(i - 1)];
      }
      pipe[0] = request.rd_grey_addr & P::kPtrMask;
    }
    PtrSyncResponse response;
    response.rd_ptr_sync = pipe[static_cast<std::size_t>(P::kLatency - 1)];
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ReadToWritePointerSyncArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<PtrSyncRequest> req{"req"};
  sc_core::sc_fifo_out<PtrSyncResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(ReadToWritePointerSyncArch);
  explicit ReadToWritePointerSyncArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    ReadToWritePointerSyncContractView<P> view;
    while (true) {
      const PtrSyncRequest request = req.read();
      const PtrSyncResponse response = view.apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace read_to_write_pointer_sync
}  // namespace cbb_sc
