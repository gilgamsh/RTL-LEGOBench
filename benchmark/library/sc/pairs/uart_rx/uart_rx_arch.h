// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `uart_rx`.
//
// RTL:      benchmark/library/rtl/uart_rx.sv
// Contract: benchmark/library/contracts/uart_0001.json
//
// Architecture-level companion: the contract view is a FRAME, not a cycle
// stream. `decode()` takes the frame that was put on the wire (data, parity
// configuration, stop-bit count and which bit was corrupted) and returns what
// the receiver must report. M_P owns the FSM, the sampling counters and the
// output timing.
//
// Frame semantics taken from the RTL:
//   * 8 data bits, least-significant bit first;
//   * parity bit = ^data for even parity, ~^data for odd parity;
//   * one-stop mode: the STOP_F sample is the single stop bit, and the RTL has
//     cleared stop_flag when it left DATA, so frame_err = !stop;
//   * two-stop mode: STOP_P samples the first stop bit into stop_flag and
//     STOP_F samples the second, so frame_err = !stop2 || !stop1;
//   * break = (frame_err for one-stop / stop_flag for two-stop) && data == 0 &&
//     parity_bit == 0.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "uart_rx_params.h"

namespace cbb_sc {
namespace uart_rx {

struct RxFrame {
  std::uint64_t data = 0;
  std::uint64_t parity_mode = 0;
  bool two_stop = false;
  bool corrupt_data = false;     // flip data bit 0
  bool corrupt_parity = false;   // invert the parity bit
  bool corrupt_stop1 = false;    // drive the first stop bit low
  bool corrupt_stop2 = false;    // drive the second stop bit low
};

struct RxResult {
  std::uint64_t data = 0;
  bool data_valid = false;
  bool parity_err = false;
  bool frame_err = false;
  bool is_break = false;
};

inline std::ostream& operator<<(std::ostream& os, const RxFrame& frame) {
  return os << "RxFrame{data=0x" << std::hex << frame.data << std::dec
            << ",parity_mode=" << frame.parity_mode
            << ",two_stop=" << frame.two_stop << "}";
}

inline std::ostream& operator<<(std::ostream& os, const RxResult& result) {
  return os << "RxResult{data=0x" << std::hex << result.data << std::dec
            << ",valid=" << result.data_valid
            << ",parity_err=" << result.parity_err
            << ",frame_err=" << result.frame_err
            << ",break=" << result.is_break << "}";
}

// The wire frame the testbench will drive, derived from the contract frame.
struct WireFrame {
  std::uint64_t data = 0;        // data actually on the wire
  std::uint64_t parity_bit = 0;  // sampled parity bit (0 when parity disabled)
  bool parity_en = false;
  bool two_stop = false;
  bool stop1 = true;
  bool stop2 = true;
};

inline WireFrame build_wire_frame(const RxFrame& frame) {
  WireFrame wire;
  wire.data = (frame.data ^ (frame.corrupt_data ? 1u : 0u)) & Params::kDataMask;
  wire.parity_en = parity_enabled(frame.parity_mode);
  wire.two_stop = frame.two_stop;
  bool parity = parity_of(wire.data);
  if (parity_even(frame.parity_mode)) {
    // even parity: the bit that makes the total count even
  } else {
    parity = !parity;
  }
  if (frame.corrupt_parity) {
    parity = !parity;
  }
  wire.parity_bit = (wire.parity_en && parity) ? 1u : 0u;
  wire.stop1 = !frame.corrupt_stop1;
  wire.stop2 = !frame.corrupt_stop2;
  return wire;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct UartRxContractView {
  static RxResult decode(const RxFrame& frame) {
    const WireFrame wire = build_wire_frame(frame);
    RxResult result;
    result.data = wire.data;
    result.data_valid = true;

    const bool stop_flag = wire.two_stop ? !wire.stop1 : false;
    result.frame_err = wire.two_stop ? (!wire.stop2 || stop_flag) : !wire.stop1;

    if (wire.parity_en) {
      const bool x = parity_of(wire.data);
      result.parity_err = parity_even(frame.parity_mode)
                              ? (!x == (wire.parity_bit != 0))
                              : (x == (wire.parity_bit != 0));
    } else {
      result.parity_err = false;
    }

    const bool break_gate = wire.two_stop ? stop_flag : result.frame_err;
    result.is_break = break_gate && wire.data == 0 && wire.parity_bit == 0;
    return result;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class UartRxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<RxFrame> req{"req"};
  sc_core::sc_fifo_out<RxResult> rsp{"rsp"};

  SC_HAS_PROCESS(UartRxArch);
  explicit UartRxArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const RxFrame frame = req.read();
      // The contract latency is one full frame on the wire.
      wait(P::kFrameTicks * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(UartRxContractView<P>::decode(frame));
    }
  }
};

}  // namespace uart_rx
}  // namespace cbb_sc
