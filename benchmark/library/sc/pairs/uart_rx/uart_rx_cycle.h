// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `uart_rx`.
//
// RTL:      benchmark/library/rtl/uart_rx.sv
// Contract: benchmark/library/contracts/uart_0001.json
//
// Cycle-accurate companion, mirroring the RTL statement by statement:
// one asynchronous active-low reset, one clocked block, a one-hot FSM with
// IDLE/DATA/PARITY/STOP_P/STOP_F/BUFF, four 3-bit sample counters, an 8-bit
// data register and the parity/frame/break flags.
//
//   Tn.pre  : i_baud_clk, i_rx, the control inputs and every register are
//             sampled; is_rx_1_to_0_edge uses the PRE-edge rx_d1_rg
//   Tn.edge : every register is written from pre-edge values, in the RTL's
//             statement order (later assignments win, exactly as in Verilog)
//   Tn.post : o_rx_ready is the combination of the post-edge frame-sync flag
//
// The parity-error register is recomputed on EVERY cycle out of reset, not only
// while a parity bit is on the wire; that is what the RTL does and it is what
// makes o_parity_err correct in BUFF.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "uart_rx_params.h"

namespace cbb_sc {
namespace uart_rx {

enum RxState : std::uint8_t {
  kIdle = 0x01,
  kData = 0x02,
  kParity = 0x04,
  kStopP = 0x08,
  kStopF = 0x10,
  kBuff = 0x20,
};

template <typename P = Params>
class UartRxCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> i_baud_clk{"i_baud_clk"};
  sc_core::sc_in<bool> i_rx_en{"i_rx_en"};
  sc_core::sc_in<std::uint64_t> i_parity_mode{"i_parity_mode"};
  sc_core::sc_in<bool> i_frame_mode{"i_frame_mode"};
  sc_core::sc_in<bool> i_rx{"i_rx"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};
  sc_core::sc_out<bool> o_data_valid{"o_data_valid"};
  sc_core::sc_in<bool> i_ready{"i_ready"};
  sc_core::sc_out<bool> o_rx_ready{"o_rx_ready"};
  sc_core::sc_out<bool> o_break{"o_break"};
  sc_core::sc_out<bool> o_parity_err{"o_parity_err"};
  sc_core::sc_out<bool> o_frame_err{"o_frame_err"};

  SC_HAS_PROCESS(UartRxCycle);
  explicit UartRxCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
  }

 private:
  // 3-bit counters wrap exactly like the RTL's logic [2:0].
  static std::uint64_t wrap3(std::uint64_t value) { return value & 0x7u; }

  void reset_regs() {
    state_ = kIdle;
    rx_d1_ = false;
    frame_sync_ = false;
    start_bit_ = true;
    parity_bit_ = false;
    stop_bit_ = false;
    data_ = 0;
    frame_err_ = false;
    parity_err_ = false;
    start_count_ = 0;
    data_count_ = 0;
    parity_count_ = 0;
    stop_count_ = 0;
    data_bits_ = 0;
    stop_flag_ = false;
    o_data_ = 0;
    o_data_valid_ = false;
    o_break_ = false;
    o_parity_err_ = false;
    o_frame_err_ = false;
  }

  void update_regs() {
    // Next-state locals, all seeded from pre-edge registers.
    std::uint8_t n_state = state_;
    bool n_rx_d1 = rx_d1_;
    bool n_frame_sync = frame_sync_;
    bool n_start_bit = start_bit_;
    bool n_parity_bit = parity_bit_;
    bool n_stop_bit = stop_bit_;
    std::uint64_t n_data = data_;
    bool n_frame_err = frame_err_;
    bool n_parity_err = parity_err_;
    std::uint64_t n_start_count = start_count_;
    std::uint64_t n_data_count = data_count_;
    std::uint64_t n_parity_count = parity_count_;
    std::uint64_t n_stop_count = stop_count_;
    std::uint64_t n_data_bits = data_bits_;
    bool n_stop_flag = stop_flag_;
    std::uint64_t n_o_data = o_data_;
    bool n_o_data_valid = o_data_valid_;
    bool n_o_break = o_break_;
    bool n_o_parity_err = o_parity_err_;
    bool n_o_frame_err = o_frame_err_;

    const bool baud = baud_clk_;
    const bool rx = rx_;
    const bool rx_en = rx_en_;
    const bool ready = ready_;
    const std::uint64_t parity_mode = parity_mode_;
    const bool frame_mode = frame_mode_;

    // De-assertion of data valid.
    if (ready) {
      n_o_data_valid = false;
    }

    // One baud clock cycle delayed version of Rx when Rx enabled.
    if (!rx_en) {
      n_rx_d1 = false;
    } else if (baud) {
      n_rx_d1 = rx;
    }

    // Continuous assign, from the PRE-edge delayed Rx.
    const bool rx_edge = rx_d1_ && !rx;

    switch (state_) {
      case kIdle:
        if (baud && rx_en) {
          if (frame_sync_) {
            n_start_count = wrap3(start_count_ + 1);
          } else if (rx_edge) {
            n_frame_sync = true;
            n_start_count = wrap3(start_count_ + 1);
          }
          if (start_count_ == 3) {
            n_start_bit = rx;
            n_frame_sync = rx ? false : n_frame_sync;
            n_start_count = rx ? 0 : wrap3(start_count_ + 1);
          }
          if (start_count_ == 7 && start_bit_ == 0) {
            n_state = kData;
          }
        }
        break;

      case kData:
        if (baud) {
          n_data_count = wrap3(data_count_ + 1);
          if (data_count_ == 3) {
            const std::uint64_t bit = rx ? 1u : 0u;
            n_data = (data_ & ~(std::uint64_t{1} << data_bits_)) |
                     (bit << data_bits_);
          }
          if (data_count_ == 7) {
            n_data_bits = wrap3(data_bits_ + 1);
            if (data_bits_ == 7) {
              if (parity_mode & 0x1u) {
                n_state = kParity;
              } else if (!frame_mode) {
                n_state = kStopF;
              } else {
                n_state = kStopP;
              }
              if (!frame_mode) {
                n_stop_flag = false;
              }
            }
          }
        }
        break;

      case kParity:
        if (baud) {
          n_parity_count = wrap3(parity_count_ + 1);
          if (parity_count_ == 3) {
            n_parity_bit = rx;
          }
          if (parity_count_ == 7) {
            n_state = frame_mode ? kStopP : kStopF;
          }
        }
        break;

      case kStopP:
        if (baud) {
          n_stop_count = wrap3(stop_count_ + 1);
          if (stop_count_ == 3) {
            n_stop_flag = !rx;
          }
          if (stop_count_ == 7) {
            n_state = kStopF;
          }
        }
        break;

      case kStopF:
        if (baud) {
          n_stop_count = wrap3(stop_count_ + 1);
          if (stop_count_ == 3) {
            n_stop_bit = rx;
            n_stop_count = 0;
            n_frame_err = rx ? stop_flag_ : true;
            n_frame_sync = false;
            n_state = kBuff;
          }
        }
        break;

      case kBuff:
        n_o_data = data_;
        n_o_break = !frame_mode
                        ? (frame_err_ && data_ == 0 && !parity_bit_)
                        : (stop_flag_ && data_ == 0 && !parity_bit_);
        n_o_parity_err = parity_err_;
        n_o_frame_err = frame_err_;
        n_o_data_valid = true;
        n_parity_bit = false;
        n_state = kIdle;
        break;

      default:
        break;
    }

    // Parity error flag computation, every cycle out of reset.
    if (parity_mode & 0x1u) {
      const bool x = parity_of(data_);
      n_parity_err = (parity_mode & 0x2u) ? (!x == parity_bit_) : (x == parity_bit_);
    } else {
      n_parity_err = false;
    }

    state_ = n_state;
    rx_d1_ = n_rx_d1;
    frame_sync_ = n_frame_sync;
    start_bit_ = n_start_bit;
    parity_bit_ = n_parity_bit;
    stop_bit_ = n_stop_bit;
    data_ = n_data;
    frame_err_ = n_frame_err;
    parity_err_ = n_parity_err;
    start_count_ = n_start_count;
    data_count_ = n_data_count;
    parity_count_ = n_parity_count;
    stop_count_ = n_stop_count;
    data_bits_ = n_data_bits;
    stop_flag_ = n_stop_flag;
    o_data_ = n_o_data;
    o_data_valid_ = n_o_data_valid;
    o_break_ = n_o_break;
    o_parity_err_ = n_o_parity_err;
    o_frame_err_ = n_o_frame_err;
  }

  void drive_outputs() {
    o_data.write(o_data_);
    o_data_valid.write(o_data_valid_);
    o_rx_ready.write(!frame_sync_);
    o_break.write(o_break_);
    o_parity_err.write(o_parity_err_);
    o_frame_err.write(o_frame_err_);
  }

  void eval() {
    if (!rstn.read()) {
      reset_regs();
      drive_outputs();
      return;
    }
    // Sample the pre-edge inputs once, like the RTL's continuous reads.
    baud_clk_ = i_baud_clk.read();
    rx_ = i_rx.read();
    rx_en_ = i_rx_en.read();
    ready_ = i_ready.read();
    parity_mode_ = i_parity_mode.read() & 0x3u;
    frame_mode_ = i_frame_mode.read();
    update_regs();
    drive_outputs();
  }

  bool baud_clk_ = false;
  bool rx_ = false;
  bool rx_en_ = false;
  bool ready_ = false;
  std::uint64_t parity_mode_ = 0;
  bool frame_mode_ = false;

  std::uint8_t state_ = kIdle;
  bool rx_d1_ = false;
  bool frame_sync_ = false;
  bool start_bit_ = true;
  bool parity_bit_ = false;
  bool stop_bit_ = false;
  std::uint64_t data_ = 0;
  bool frame_err_ = false;
  bool parity_err_ = false;
  std::uint64_t start_count_ = 0;
  std::uint64_t data_count_ = 0;
  std::uint64_t parity_count_ = 0;
  std::uint64_t stop_count_ = 0;
  std::uint64_t data_bits_ = 0;
  bool stop_flag_ = false;
  std::uint64_t o_data_ = 0;
  bool o_data_valid_ = false;
  bool o_break_ = false;
  bool o_parity_err_ = false;
  bool o_frame_err_ = false;
};

}  // namespace uart_rx
}  // namespace cbb_sc
