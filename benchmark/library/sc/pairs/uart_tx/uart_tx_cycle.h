// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `uart_tx`.
//
// RTL:      benchmark/library/rtl/uart_tx.sv
// Contract: benchmark/library/contracts/uart_0001.json
//
// Cycle-accurate companion: one asynchronous active-low reset, one clocked
// block, a one-hot FSM (IDLE/START/DATA/PARITY/BREAK/STOP) and one bit per
// i_baud_clk tick.
//
//   Tn.pre  : i_baud_clk, the control inputs and every register are sampled
//   Tn.edge : every register is written from pre-edge values in the RTL's
//             statement order (later assignments win)
//   Tn.post : o_tx and o_ready drive the post-edge registers
//
// o_ready is ready_rg, which only ever loads 1 inside IDLE, so it stays low for
// the whole frame and is not re-asserted until the FSM is back in IDLE.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "uart_tx_params.h"

namespace cbb_sc {
namespace uart_tx {

enum TxState : std::uint8_t {
  kIdle = 0x01,
  kStart = 0x02,
  kData = 0x04,
  kParity = 0x08,
  kBreak = 0x10,
  kStop = 0x20,
};

template <typename P = Params>
class UartTxCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> i_baud_clk{"i_baud_clk"};
  sc_core::sc_in<std::uint64_t> i_parity_mode{"i_parity_mode"};
  sc_core::sc_in<bool> i_frame_mode{"i_frame_mode"};
  sc_core::sc_in<bool> i_break_en{"i_break_en"};
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<bool> i_data_valid{"i_data_valid"};
  sc_core::sc_out<bool> o_ready{"o_ready"};
  sc_core::sc_out<bool> o_tx{"o_tx"};

  SC_HAS_PROCESS(UartTxCycle);
  explicit UartTxCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
  }

 private:
  void reset_regs() {
    o_tx_ = true;
    state_ = kIdle;
    data_ = 0;
    parity_ = false;
    ready_ = false;
    break_flag_ = false;
    tx_count_ = 0;
    stop_count_ = false;
  }

  void update_regs() {
    std::uint8_t n_state = state_;
    std::uint64_t n_data = data_;
    bool n_parity = parity_;
    bool n_ready = ready_;
    bool n_break_flag = break_flag_;
    std::uint64_t n_tx_count = tx_count_;
    bool n_stop_count = stop_count_;
    bool n_o_tx = o_tx_;

    const bool baud = baud_clk_;
    const bool parity_en = (parity_mode_ & 0x1u) != 0;
    const bool parity_even_bit = (parity_mode_ & 0x2u) != 0;

    switch (state_) {
      case kIdle:
        n_o_tx = true;
        n_ready = true;
        if (data_valid_ & ready_) {
          n_data = break_en_ ? std::uint64_t{0} : (data_in_ & P::kDataMask);
          n_break_flag = break_en_;
          n_ready = false;
          n_state = kStart;
        }
        break;

      case kStart:
        if (baud) {
          n_o_tx = false;
          n_state = kData;
        }
        break;

      case kData:
        if (baud) {
          n_tx_count = (tx_count_ + 1) & 0x7u;
          if (tx_count_ == 7) {
            n_tx_count = 0;
            if (parity_en) {
              n_state = kParity;
            } else if (break_flag_) {
              n_state = kBreak;
            } else {
              n_state = kStop;
            }
          }
          n_o_tx = ((data_ >> tx_count_) & 1u) != 0;
        }
        break;

      case kParity:
        if (baud) {
          n_o_tx = break_flag_ ? false : parity_;
          n_state = break_flag_ ? kBreak : kStop;
        }
        break;

      case kBreak:
        if (baud) {
          n_o_tx = false;
          n_state = kStop;
        }
        break;

      case kStop:
        if (baud) {
          n_stop_count = !stop_count_;
          if (stop_count_ == frame_mode_) {
            n_stop_count = false;
            n_state = kIdle;
          }
          n_o_tx = true;
        }
        break;

      default:
        break;
    }

    // Parity bit computation, every cycle out of reset.
    const bool x = parity_of(data_);
    n_parity = parity_even_bit ? x : !x;

    state_ = n_state;
    data_ = n_data;
    parity_ = n_parity;
    ready_ = n_ready;
    break_flag_ = n_break_flag;
    tx_count_ = n_tx_count;
    stop_count_ = n_stop_count;
    o_tx_ = n_o_tx;
  }

  void drive_outputs() {
    o_tx.write(o_tx_);
    o_ready.write(ready_);
  }

  void eval() {
    if (!rstn.read()) {
      reset_regs();
      drive_outputs();
      return;
    }
    baud_clk_ = i_baud_clk.read();
    parity_mode_ = i_parity_mode.read() & 0x3u;
    frame_mode_ = i_frame_mode.read();
    break_en_ = i_break_en.read();
    data_in_ = i_data.read() & P::kDataMask;
    data_valid_ = i_data_valid.read();
    update_regs();
    drive_outputs();
  }

  bool baud_clk_ = false;
  std::uint64_t parity_mode_ = 0;
  bool frame_mode_ = false;
  bool break_en_ = false;
  std::uint64_t data_in_ = 0;
  bool data_valid_ = false;

  std::uint8_t state_ = kIdle;
  std::uint64_t data_ = 0;
  bool parity_ = false;
  bool ready_ = false;
  bool break_flag_ = false;
  std::uint64_t tx_count_ = 0;
  bool stop_count_ = false;
  bool o_tx_ = true;
};

}  // namespace uart_tx
}  // namespace cbb_sc
