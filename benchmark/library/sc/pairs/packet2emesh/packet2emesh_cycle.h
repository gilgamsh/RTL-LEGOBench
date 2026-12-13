// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `packet2emesh`.
//
// RTL:      benchmark/library/rtl/packet2emesh.sv (module packet2emesh_edma_0008)
// Contract: benchmark/library/contracts/edma_0008.json
//
// Cycle-accurate companion: the module is a bank of continuous assigns with no
// registers and no reset, so a combinational process sensitive to packet_in is
// the faithful model. The output settles in the same delta cycle as the input.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "packet2emesh_params.h"

namespace cbb_sc {
namespace packet2emesh {

template <typename P = Params>
class Packet2EmeshCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> packet_in{"packet_in"};
  sc_core::sc_out<bool> write_in{"write_in"};
  sc_core::sc_out<std::uint64_t> datamode_in{"datamode_in"};
  sc_core::sc_out<std::uint64_t> ctrlmode_in{"ctrlmode_in"};
  sc_core::sc_out<std::uint64_t> dstaddr_in{"dstaddr_in"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> srcaddr_in{"srcaddr_in"};

  SC_HAS_PROCESS(Packet2EmeshCycle);
  explicit Packet2EmeshCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << packet_in;
  }

 private:
  void eval() {
    const std::uint64_t packet = packet_in.read();
    write_in.write((packet & 1u) != 0);
    datamode_in.write((packet >> 1) & 0x3u);
    ctrlmode_in.write((packet >> 3) & 0x1Fu);
    dstaddr_in.write((packet >> 8) & P::kAddrMask);
    data_in.write((packet >> (8 + P::kAddrWidth)) & P::kAddrMask);
    srcaddr_in.write((packet >> (8 + 2 * P::kAddrWidth)) & P::kAddrMask);
  }
};

}  // namespace packet2emesh
}  // namespace cbb_sc
