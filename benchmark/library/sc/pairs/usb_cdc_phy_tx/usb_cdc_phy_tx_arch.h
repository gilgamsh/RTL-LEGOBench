// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_phy_tx` (RTL module phy_tx).
//
// RTL:      benchmark/library/rtl/usb_cdc_phy_tx.v
// Contract: none; the RTL is the source of truth.
//
// Architecture-level companion: the contract view is the PACKET, not the cycle.
// `encode()` turns a byte sequence into the USB full-speed line states the PHY
// must produce: the sync pattern, the NRZI-encoded data bytes (LSB first) with
// a stuff bit after six consecutive ones, then EOP. M_P owns the FSM, the
// clk_gate_i gating and the ready handshake.
//
// Line state convention used here matches the RTL: the pair is driven as
// (dp, dn) with (1,0) = J, (0,1) = K, (0,0) = SE0.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_phy_tx_params.h"

namespace cbb_sc {
namespace usb_cdc_phy_tx {

struct TxRequest {
  std::vector<std::uint64_t> bytes;
};

struct LineBit {
  bool dp = true;
  bool dn = false;
};

inline std::ostream& operator<<(std::ostream& os, const LineBit& bit) {
  return os << "LineBit{dp=" << bit.dp << ",dn=" << bit.dn << "}";
}

// Needed because the pair carries a whole packet on an sc_fifo.
inline std::ostream& operator<<(std::ostream& os, const std::vector<LineBit>& bits) {
  os << "Packet{";
  for (const LineBit& bit : bits) {
    os << (bit.dp && !bit.dn ? 'J' : (!bit.dp && bit.dn ? 'K' : 'S'));
  }
  return os << "}";
}

inline std::ostream& operator<<(std::ostream& os, const TxRequest& request) {
  os << "TxRequest{";
  for (std::size_t i = 0; i < request.bytes.size(); ++i) {
    os << (i ? "," : "") << "0x" << std::hex << request.bytes[i] << std::dec;
  }
  return os << "}";
}

// Contract-level functional view, usable without a simulation kernel.
struct PhyTxContractView {
  // NRZI: a 0 bit toggles the line, a 1 bit holds it.
  static std::vector<LineBit> encode(const std::vector<std::uint64_t>& bytes) {
    std::vector<LineBit> out;
    bool level = true;  // J
    int ones = 0;

    // Sync: 00000001, i.e. seven zeros then a one.
    const std::uint64_t sync = Params::kSyncByte;
    for (int i = 0; i < 8; ++i) {
      const bool bit = ((sync >> i) & 1u) != 0;
      if (!bit) {
        level = !level;
      }
      out.push_back(LineBit{level, !level});
      ones = bit ? ones + 1 : 0;
    }

    for (std::uint64_t byte : bytes) {
      for (int i = 0; i < 8; ++i) {
        const bool bit = ((byte >> i) & 1u) != 0;
        if (ones == 6) {
          // Stuff bit: the RTL toggles the line and resets the run counter
          // without consuming a data bit.
          level = !level;
          out.push_back(LineBit{level, !level});
          ones = 0;
        }
        if (!bit) {
          level = !level;
        }
        out.push_back(LineBit{level, !level});
        ones = bit ? ones + 1 : 0;
      }
    }

    // EOP. The RTL spends FIVE bit slots here, not two:
    //   * the transition cycle flushes the data register, whose LSB is now 0,
    //     so it toggles the line like a zero data bit;
    //   * the four ST_EOP slots drive 0xF9 >> k, i.e. SE0, SE0, J, and a final
    //     J on the cycle that returns to IDLE.
    const LineBit eop_slots[4] = {
        {false, false},  // data 0x7C -> SE0
        {false, false},  // data 0x3E -> SE0
        {true, false},   // data 0x1F -> J
        {true, false},   // back in IDLE, nrzi held at 1 -> J
    };
    for (const LineBit& bit : eop_slots) {
      out.push_back(bit);
    }
    return out;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
class PhyTxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<TxRequest> req{"req"};
  sc_core::sc_fifo_out<std::vector<LineBit>> rsp{"rsp"};

  SC_HAS_PROCESS(PhyTxArch);
  explicit PhyTxArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const TxRequest request = req.read();
      // One bit period per emitted line bit.
      wait(request.bytes.size() * 8 * Params::kBitSamples * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(PhyTxContractView::encode(request.bytes));
    }
  }
};

}  // namespace usb_cdc_phy_tx
}  // namespace cbb_sc
