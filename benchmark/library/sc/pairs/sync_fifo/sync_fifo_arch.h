// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `sync_fifo`.
//
// RTL:      benchmark/library/rtl/sync_fifo.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view of the single-clock FIFO: a power-of-two ring with
// one extra pointer bit for full/empty discrimination and a combinational
// (zero-latency) read port. The RTL does NOT gate push/pop on full/empty, so
// neither does this view.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "sync_fifo_params.h"

namespace cbb_sc {
namespace sync_fifo {

struct FifoRequest {
  bool push = false;
  std::uint64_t push_data = 0;
  bool pop = false;
};

struct FifoResponse {
  std::uint64_t pop_data = 0;
  bool full = false;
  bool empty = false;
};

inline std::ostream& operator<<(std::ostream& os, const FifoRequest& request) {
  return os << "FifoRequest{push=" << request.push << ",push_data=0x" << std::hex
            << request.push_data << std::dec << ",pop=" << request.pop << "}";
}

inline std::ostream& operator<<(std::ostream& os, const FifoResponse& response) {
  return os << "FifoResponse{pop_data=0x" << std::hex << response.pop_data << std::dec
            << ",full=" << response.full << ",empty=" << response.empty << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SyncFifoContractView {
  std::vector<std::uint64_t> mem{std::vector<std::uint64_t>(P::kDepth, 0)};
  std::uint64_t rd_ptr = 0;
  std::uint64_t wr_ptr = 0;

  FifoResponse apply(const FifoRequest& request) {
    // Memory write and pointer update land together; the read port sees the
    // post-update pointer.
    if (request.push) {
      mem[wr_ptr & P::kIndexMask] = request.push_data & P::kDataMask;
    }
    if (request.push && request.pop) {
      wr_ptr = (wr_ptr + 1) & P::kPtrMask;
      rd_ptr = (rd_ptr + 1) & P::kPtrMask;
    } else if (request.push) {
      wr_ptr = (wr_ptr + 1) & P::kPtrMask;
    } else if (request.pop) {
      rd_ptr = (rd_ptr + 1) & P::kPtrMask;
    }
    FifoResponse response;
    response.pop_data = mem[rd_ptr & P::kIndexMask];
    response.empty = wr_ptr == rd_ptr;
    response.full = ((wr_ptr >> P::kPtrW) != (rd_ptr >> P::kPtrW)) &&
                    ((wr_ptr & P::kIndexMask) == (rd_ptr & P::kIndexMask));
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SyncFifoArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<FifoRequest> req{"req"};
  sc_core::sc_fifo_out<FifoResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(SyncFifoArch);
  explicit SyncFifoArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    SyncFifoContractView<P> view;
    while (true) {
      const FifoRequest request = req.read();
      rsp.write(view.apply(request));
    }
  }
};

}  // namespace sync_fifo
}  // namespace cbb_sc
