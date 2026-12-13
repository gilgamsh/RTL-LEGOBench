// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_phy_tx` (RTL module phy_tx).
//
// RTL:      benchmark/library/rtl/usb_cdc_phy_tx.v
// Contract: none.
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset. The RTL is a
// combinational next-state block (with the combinational output tx_ready) plus
// one register bank gated by clk_gate_i.
//
//   Tn.pre  : clk_gate_i, tx_valid_i, tx_data_i and every register are sampled
//   Tn.edge : the next-state values are copied into the registers, but ONLY on
//             a cycle where clk_gate_i is high
//   Tn.post : tx_en_o/dp_tx_o/dn_tx_o come from the post-edge registers, and
//             tx_ready_o is combinational -- and because the RTL's comb block
//             lists the state registers in its sensitivity list, it re-evaluates
//             AFTER the gated edge, so tx_ready_o reflects the POST-edge state.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_phy_tx_params.h"

namespace cbb_sc {
namespace usb_cdc_phy_tx {

enum TxState : std::uint8_t { kStIdle = 0, kStSync = 1, kStData = 2, kStEop = 3 };

class PhyTxCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};
  sc_core::sc_in<bool> tx_valid{"tx_valid"};
  sc_core::sc_in<std::uint64_t> tx_data{"tx_data"};
  sc_core::sc_out<bool> tx_en{"tx_en"};
  sc_core::sc_out<bool> dp_tx{"dp_tx"};
  sc_core::sc_out<bool> dn_tx{"dn_tx"};
  sc_core::sc_out<bool> tx_ready{"tx_ready"};

  SC_HAS_PROCESS(PhyTxCycle);
  explicit PhyTxCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
  }

 private:
  static std::uint64_t wrap3(std::uint64_t v) { return v & 0x7u; }

  void reset_regs() {
    state_ = kStIdle;
    bit_cnt_ = 7;
    data_ = 0x80;
    stuffing_ = 0;
    nrzi_ = true;
  }

  // The RTL's combinational always block, evaluated from pre-edge registers.
  void compute_comb() {
    state_d_ = state_;
    bit_cnt_d_ = bit_cnt_;
    data_d_ = data_;
    stuffing_d_ = stuffing_;
    nrzi_d_ = nrzi_;

    const bool valid = tx_valid.read();
    const std::uint64_t in_data = tx_data.read() & 0xFFu;

    if (stuffing_ == 6) {
      stuffing_d_ = 0;
      nrzi_d_ = !nrzi_;
      return;
    }
    bit_cnt_d_ = wrap3(bit_cnt_ - 1);
    data_d_ = (data_ >> 1) & 0xFFu;
    if ((data_ & 1u) != 0) {
      stuffing_d_ = wrap3(stuffing_ + 1);
    } else {
      stuffing_d_ = 0;
      nrzi_d_ = !nrzi_;
    }
    switch (state_) {
      case kStIdle:
        if (valid) {
          state_d_ = kStSync;
        } else {
          bit_cnt_d_ = 7;
          data_d_ = 0x80;
          nrzi_d_ = true;
        }
        stuffing_d_ = 0;
        break;
      case kStSync:
        if (bit_cnt_ == 0) {
          if (valid) {
            state_d_ = kStData;
            bit_cnt_d_ = 7;
            data_d_ = in_data;
            ready_ = true;
          } else {
            state_d_ = kStIdle;
            bit_cnt_d_ = 7;
            data_d_ = 0x80;
            stuffing_d_ = 0;
            nrzi_d_ = true;
          }
        }
        break;
      case kStData:
        if (bit_cnt_ == 0) {
          if (valid) {
            bit_cnt_d_ = 7;
            data_d_ = in_data;
            ready_ = true;
          } else {
            state_d_ = kStEop;
            bit_cnt_d_ = 3;
            data_d_ = 0xF9;
          }
        }
        break;
      case kStEop:
        if (bit_cnt_ == 0) {
          state_d_ = kStIdle;
          bit_cnt_d_ = 7;
          data_d_ = 0x80;
        }
        stuffing_d_ = 0;
        nrzi_d_ = true;
        break;
      default:
        state_d_ = kStIdle;
        bit_cnt_d_ = 7;
        data_d_ = 0x80;
        stuffing_d_ = 0;
        nrzi_d_ = true;
        break;
    }
  }

  void update_regs() {
    if (!clk_gate.read()) {
      return;
    }
    state_ = state_d_;
    bit_cnt_ = bit_cnt_d_;
    data_ = data_d_;
    stuffing_ = stuffing_d_;
    nrzi_ = nrzi_d_;
  }

  void drive_outputs() {
    // tx_ready_o is the RTL's combinational output, re-evaluated after the
    // register update (the state registers are in the comb sensitivity list).
    ready_ = ((state_ == kStSync || state_ == kStData) && bit_cnt_ == 0 &&
              tx_valid.read());
    tx_en.write(state_ != kStIdle);
    const bool se0 = (state_ == kStEop) && ((data_ & 1u) == 0);
    dp_tx.write(se0 ? false : nrzi_);
    dn_tx.write(se0 ? false : !nrzi_);
    tx_ready.write(ready_);
  }

  void eval() {
    if (!rstn.read()) {
      reset_regs();
      ready_ = false;
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint8_t state_ = kStIdle;
  std::uint64_t bit_cnt_ = 7;
  std::uint64_t data_ = 0x80;
  std::uint64_t stuffing_ = 0;
  bool nrzi_ = true;

  std::uint8_t state_d_ = kStIdle;
  std::uint64_t bit_cnt_d_ = 7;
  std::uint64_t data_d_ = 0x80;
  std::uint64_t stuffing_d_ = 0;
  bool nrzi_d_ = true;
  bool ready_ = false;
};

}  // namespace usb_cdc_phy_tx
}  // namespace cbb_sc
