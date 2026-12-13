// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `emesh2packet`.
//
// RTL:      benchmark/library/rtl/emesh2packet.sv (module emesh2packet_edma_0008)
// Contract: benchmark/library/contracts/edma_0008.json
//
// Cycle-accurate companion: the module is a bank of continuous assigns with no
// registers and no reset, so a combinational process sensitive to the six field
// inputs is the faithful model.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "emesh2packet_params.h"

namespace cbb_sc {
namespace emesh2packet {

template <typename P = Params>
class Emesh2PacketCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> write_out{"write_out"};
  sc_core::sc_in<std::uint64_t> datamode_out{"datamode_out"};
  sc_core::sc_in<std::uint64_t> ctrlmode_out{"ctrlmode_out"};
  sc_core::sc_in<std::uint64_t> dstaddr_out{"dstaddr_out"};
  sc_core::sc_in<std::uint64_t> data_out{"data_out"};
  sc_core::sc_in<std::uint64_t> srcaddr_out{"srcaddr_out"};
  sc_core::sc_out<std::uint64_t> packet_out{"packet_out"};

  SC_HAS_PROCESS(Emesh2PacketCycle);
  explicit Emesh2PacketCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << write_out << datamode_out << ctrlmode_out << dstaddr_out << data_out
              << srcaddr_out;
  }

 private:
  void eval() {
    std::uint64_t packet = write_out.read() ? 1u : 0u;
    packet |= (datamode_out.read() & 0x3u) << 1;
    packet |= (ctrlmode_out.read() & 0x1Fu) << 3;
    packet |= (dstaddr_out.read() & P::kAddrMask) << 8;
    packet |= (data_out.read() & P::kAddrMask) << (8 + P::kAddrWidth);
    packet |= (srcaddr_out.read() & P::kAddrMask) << (8 + 2 * P::kAddrWidth);
    packet_out.write(packet & P::kPacketMask);
  }
};

}  // namespace emesh2packet
}  // namespace cbb_sc
