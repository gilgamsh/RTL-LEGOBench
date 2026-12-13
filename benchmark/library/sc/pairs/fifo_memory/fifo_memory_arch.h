// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `fifo_memory`.
//
// RTL:      benchmark/library/rtl/fifo_memory.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Architecture-level view of a dual-port RAM: a write port gated by
// `i_wr_clk_en && !i_wr_full` and a read port with one registered cycle of
// latency. Reads and writes that land on the same cycle return the *old* word,
// exactly like the RTL's non-blocking assignments.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "fifo_memory_params.h"

namespace cbb_sc {
namespace fifo_memory {

struct MemoryRequest {
  bool wr_en = false;
  bool wr_full = false;
  std::uint64_t wr_addr = 0;
  std::uint64_t wr_data = 0;
  bool rd_en = false;
  std::uint64_t rd_addr = 0;
};

struct MemoryResponse {
  std::uint64_t rd_data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const MemoryRequest& request) {
  return os << "MemoryRequest{wr_en=" << request.wr_en << ",full=" << request.wr_full
            << ",wr_addr=0x" << std::hex << request.wr_addr << ",wr_data=0x"
            << request.wr_data << std::dec << ",rd_en=" << request.rd_en
            << ",rd_addr=0x" << std::hex << request.rd_addr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const MemoryResponse& response) {
  return os << "MemoryResponse{rd_data=0x" << std::hex << response.rd_data << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct FifoMemoryContractView {
  std::vector<std::uint64_t> mem{std::vector<std::uint64_t>(P::kDepth, 0)};
  std::uint64_t rd_data = 0;

  MemoryResponse apply(const MemoryRequest& request) {
    const std::uint64_t addr = request.rd_addr & P::kAddrMask;
    const std::uint64_t next_rd = request.rd_en ? mem[addr] : rd_data;
    if (request.wr_en && !request.wr_full) {
      mem[request.wr_addr & P::kAddrMask] = request.wr_data & P::kDataMask;
    }
    rd_data = next_rd;
    MemoryResponse response;
    response.rd_data = rd_data;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class FifoMemoryArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<MemoryRequest> req{"req"};
  sc_core::sc_fifo_out<MemoryResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(FifoMemoryArch);
  explicit FifoMemoryArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    FifoMemoryContractView<P> view;
    while (true) {
      const MemoryRequest request = req.read();
      const MemoryResponse response = view.apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace fifo_memory
}  // namespace cbb_sc
