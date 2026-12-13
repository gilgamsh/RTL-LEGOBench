// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `uart_tx`.
//
// RTL:      benchmark/library/rtl/uart_tx.sv
// Contract: benchmark/library/contracts/uart_0001.json
//
// Architecture-level companion: the contract view is the BIT SEQUENCE of one
// frame, one bit per baud tick. M_P owns the FSM, the ready handshake and the
// register timing.
//
// Frame layout taken from the RTL:
//   start(0), 8 data bits least-significant first, [parity], [break 0],
//   stop(1) x (i_frame_mode ? 2 : 1).
// With i_break_en the buffered word is forced to 8'h00 and the parity slot is
// driven 0 (the RTL muxes break_flag over parity_rg).
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "uart_tx_params.h"

namespace cbb_sc {
namespace uart_tx {

struct TxFrame {
  std::uint64_t data = 0;
  std::uint64_t parity_mode = 0;
  bool frame_mode = false;   // 1 = two stop bits
  bool break_en = false;
};

struct TxBits {
  std::array<bool, 16> bits{};
  int length = 0;
  bool ready = false;        // true once a frame has been accepted
};

inline std::ostream& operator<<(std::ostream& os, const TxFrame& frame) {
  return os << "TxFrame{data=0x" << std::hex << frame.data << std::dec
            << ",parity_mode=" << frame.parity_mode
            << ",two_stop=" << frame.frame_mode << ",break=" << frame.break_en << "}";
}

inline std::ostream& operator<<(std::ostream& os, const TxBits& bits) {
  os << "TxBits{len=" << bits.length << ",bits=";
  for (int i = 0; i < bits.length; ++i) {
    os << (bits.bits[static_cast<std::size_t>(i)] ? '1' : '0');
  }
  return os << "}";
}

constexpr int frame_length(const TxFrame& frame) {
  return 9 + (parity_enabled(frame.parity_mode) ? 1 : 0) + (frame.break_en ? 1 : 0) +
         (frame.frame_mode ? 2 : 1);
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct UartTxContractView {
  static TxBits encode(const TxFrame& frame) {
    TxBits out;
    const std::uint64_t word =
        (frame.break_en ? std::uint64_t{0} : frame.data) & P::kDataMask;
    bool parity = parity_of(word);
    if (!parity_even(frame.parity_mode)) {
      parity = !parity;
    }
    int n = 0;
    out.bits[static_cast<std::size_t>(n++)] = false;  // start bit
    for (int i = 0; i < P::kDataWidth; ++i) {
      out.bits[static_cast<std::size_t>(n++)] = ((word >> i) & 1u) != 0;
    }
    if (parity_enabled(frame.parity_mode)) {
      out.bits[static_cast<std::size_t>(n++)] = frame.break_en ? false : parity;
    }
    if (frame.break_en) {
      out.bits[static_cast<std::size_t>(n++)] = false;  // BREAK state
    }
    out.bits[static_cast<std::size_t>(n++)] = true;     // first stop bit
    if (frame.frame_mode) {
      out.bits[static_cast<std::size_t>(n++)] = true;   // second stop bit
    }
    out.length = n;
    out.ready = true;
    return out;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class UartTxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<TxFrame> req{"req"};
  sc_core::sc_fifo_out<TxBits> rsp{"rsp"};

  SC_HAS_PROCESS(UartTxArch);
  explicit UartTxArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const TxFrame frame = req.read();
      // The contract latency is one frame on the wire, one bit per baud tick.
      wait(frame_length(frame) * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(UartTxContractView<P>::encode(frame));
    }
  }
};

}  // namespace uart_tx
}  // namespace cbb_sc
