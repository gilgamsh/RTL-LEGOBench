// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `emesh2packet`.
//
// RTL:      benchmark/library/rtl/emesh2packet.sv (module emesh2packet_edma_0008)
// Contract: benchmark/library/contracts/edma_0008.json
//
// Architecture-level companion: the EMESH packet layout as a contract surface.
// packet[0] = write, packet[2:1] = datamode, packet[7:3] = ctrlmode, then the
// three address-width fields from bit 8. Combinational, no reset.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "emesh2packet_params.h"

namespace cbb_sc {
namespace emesh2packet {

struct PackRequest {
  bool write = false;
  std::uint64_t datamode = 0;
  std::uint64_t ctrlmode = 0;
  std::uint64_t dstaddr = 0;
  std::uint64_t data = 0;
  std::uint64_t srcaddr = 0;
};

struct PackResponse {
  std::uint64_t packet = 0;
};

inline std::ostream& operator<<(std::ostream& os, const PackRequest& request) {
  return os << "PackRequest{write=" << request.write << ",datamode=" << request.datamode
            << ",ctrlmode=" << request.ctrlmode << ",dst=0x" << std::hex
            << request.dstaddr << ",data=0x" << request.data << ",src=0x"
            << request.srcaddr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const PackResponse& response) {
  return os << "PackResponse{packet=0x" << std::hex << response.packet << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct Emesh2PacketContractView {
  static PackResponse apply(const PackRequest& request) {
    std::uint64_t packet = request.write ? 1u : 0u;
    packet |= (request.datamode & 0x3u) << 1;
    packet |= (request.ctrlmode & 0x1Fu) << 3;
    packet |= (request.dstaddr & P::kAddrMask) << 8;
    packet |= (request.data & P::kAddrMask) << (8 + P::kAddrWidth);
    packet |= (request.srcaddr & P::kAddrMask) << (8 + 2 * P::kAddrWidth);
    PackResponse response;
    response.packet = packet & P::kPacketMask;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class Emesh2PacketArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<PackRequest> req{"req"};
  sc_core::sc_fifo_out<PackResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(Emesh2PacketArch);
  explicit Emesh2PacketArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      rsp.write(Emesh2PacketContractView<P>::apply(req.read()));
    }
  }
};

}  // namespace emesh2packet
}  // namespace cbb_sc
