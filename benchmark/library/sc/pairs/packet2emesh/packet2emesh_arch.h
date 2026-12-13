// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `packet2emesh`.
//
// RTL:      benchmark/library/rtl/packet2emesh.sv (module packet2emesh_edma_0008)
// Contract: benchmark/library/contracts/edma_0008.json
//
// Architecture-level companion: the EMESH packet layout as a contract surface.
// Bit 0 is the write enable, bits [2:1] the data mode, bits [7:3] the control
// mode, and three address-width fields follow from bit 8. Nothing is validated
// and nothing is registered.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "packet2emesh_params.h"

namespace cbb_sc {
namespace packet2emesh {

struct UnpackRequest {
  std::uint64_t packet = 0;
};

struct UnpackResponse {
  bool write = false;
  std::uint64_t datamode = 0;
  std::uint64_t ctrlmode = 0;
  std::uint64_t dstaddr = 0;
  std::uint64_t data = 0;
  std::uint64_t srcaddr = 0;
};

inline std::ostream& operator<<(std::ostream& os, const UnpackRequest& request) {
  return os << "UnpackRequest{packet=0x" << std::hex << request.packet << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const UnpackResponse& response) {
  return os << "UnpackResponse{write=" << response.write
            << ",datamode=" << response.datamode << ",ctrlmode=" << response.ctrlmode
            << ",dst=0x" << std::hex << response.dstaddr << ",data=0x" << response.data
            << ",src=0x" << response.srcaddr << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct Packet2EmeshContractView {
  static UnpackResponse apply(const UnpackRequest& request) {
    const std::uint64_t packet = request.packet;
    UnpackResponse response;
    response.write = (packet & 1u) != 0;
    response.datamode = (packet >> 1) & 0x3u;
    response.ctrlmode = (packet >> 3) & 0x1Fu;
    response.dstaddr = (packet >> 8) & P::kAddrMask;
    response.data = (packet >> (8 + P::kAddrWidth)) & P::kAddrMask;
    response.srcaddr = (packet >> (8 + 2 * P::kAddrWidth)) & P::kAddrMask;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class Packet2EmeshArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<UnpackRequest> req{"req"};
  sc_core::sc_fifo_out<UnpackResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(Packet2EmeshArch);
  explicit Packet2EmeshArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      rsp.write(Packet2EmeshContractView<P>::apply(req.read()));
    }
  }
};

}  // namespace packet2emesh
}  // namespace cbb_sc
