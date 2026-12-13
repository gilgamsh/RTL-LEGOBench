// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_phy_rx` (RTL module phy_rx).
//
// RTL:      benchmark/library/rtl/usb_cdc_phy_rx.v
// Contract: none.
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset. Clock-enable
// map, straight from the RTL:
//   * every posedge clk_i  : dp_q/dn_q (3-deep shift) and sample_cnt_q;
//   * sample_clk           : nrzi_q, rx_en_q and the whole RX FSM
//                            (rx_state_q/shift_register_q/rx_data_q/
//                            stuffing_cnt_q) plus the q-stage of the valid/err/
//                            eop pipeline;
//   * clk_gate_i           : cnt_q/state_q/dp_pu_q/bus_reset_q, se0_q and the
//                            qq-stage of the valid/err/eop pipeline.
// sample_clk is combinational from sample_cnt_q == VALID_SAMPLES-1.
//
//   Tn.pre  : inputs and registers are sampled; compute_comb() evaluates the
//             RTL's combinational blocks from those PRE-EDGE values
//   Tn.edge : update_regs() commits them (pre-edge values only)
//   Tn.post : drive_outputs() publishes the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_phy_rx_params.h"

namespace cbb_sc {
namespace usb_cdc_phy_rx {

enum AttachState : std::uint8_t {
  kStReset = 0,
  kStDetached = 1,
  kStAttached = 2,
  kStEnabled = 3,
  kStDetach = 4
};

enum RxState : std::uint8_t {
  kRxIdle = 0,
  kRxSync = 1,
  kRxData = 2,
  kRxEop = 3,
  kRxErr = 4
};

class PhyRxCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};
  sc_core::sc_in<bool> rx_en{"rx_en"};
  sc_core::sc_in<bool> usb_detach{"usb_detach"};
  sc_core::sc_in<bool> dp_rx{"dp_rx"};
  sc_core::sc_in<bool> dn_rx{"dn_rx"};
  sc_core::sc_out<std::uint64_t> rx_data{"rx_data"};
  sc_core::sc_out<bool> rx_valid{"rx_valid"};
  sc_core::sc_out<bool> rx_err{"rx_err"};
  sc_core::sc_out<bool> bus_reset{"bus_reset"};
  sc_core::sc_out<bool> rx_ready{"rx_ready"};
  sc_core::sc_out<bool> dp_pu{"dp_pu"};

  SC_HAS_PROCESS(PhyRxCycle);
  explicit PhyRxCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
  }

 private:
  static std::uint64_t bits_of(std::uint64_t v, int hi, int lo) {
    return (v >> lo) & ((std::uint64_t{1} << (hi - lo + 1)) - 1);
  }

  void reset_regs() {
    dp_q_ = 0;
    dn_q_ = 0;
    sample_cnt_q_ = 0;
    nrzi_q_ = 0;
    se0_q_ = false;
    cnt_q_ = 0;
    state_q_ = kStReset;
    dp_pu_q_ = false;
    bus_reset_q_ = false;
    rx_en_q_ = false;
    rx_state_q_ = kRxIdle;
    shift_register_q_ = 0x100;
    rx_data_q_ = 0;
    stuffing_cnt_q_ = 0;
    rx_valid_q_ = false;
    rx_err_q_ = false;
    rx_eop_q_ = false;
    rx_valid_qq_ = false;
    rx_err_qq_ = false;
    rx_eop_qq_ = false;
  }

  // The RTL's combinational blocks, evaluated from pre-edge registers.
  void compute_comb() {
    const bool dp0 = (dp_q_ & 1u) != 0;
    const bool dn0 = (dn_q_ & 1u) != 0;
    if (dp0 && !dn0) {
      nrzi_ = kDj;
    } else if (!dp0 && dn0) {
      nrzi_ = kDk;
    } else if (!dp0 && !dn0) {
      nrzi_ = kSe0;
    } else {
      nrzi_ = kSe1;
    }

    sample_clk_ = sample_cnt_q_ == Params::kValidSamples - 1;

    // ---- attach / detach / bus-reset FSM -------------------------------
    cnt_d_ = 0;
    state_d_ = state_q_;
    dp_pu_d_ = false;
    bus_reset_d_ = false;
    if (usb_detach.read() && state_q_ != kStDetach) {
      state_d_ = kStDetach;
    } else {
      switch (state_q_) {
        case kStReset:
          state_d_ = kStDetached;
          break;
        case kStDetached:
          cnt_d_ = (cnt_q_ + 1) & Params::kCntMask;
          if (bits_of(cnt_q_, Params::kCntWidth - 1, Params::kCntWidth - 2) == 3) {
            state_d_ = kStAttached;  // TSIGATT = 16 ms
          }
          break;
        case kStAttached:
          cnt_d_ = (cnt_q_ + 1) & Params::kCntMask;
          dp_pu_d_ = true;
          if (bits_of(cnt_q_, Params::kCntWidth - 9, Params::kCntWidth - 10) == 3) {
            state_d_ = kStEnabled;  // "16 ms + 64 us"
          }
          break;
        case kStEnabled:
          dp_pu_d_ = true;
          bus_reset_d_ = bus_reset_q_ && se0_q_;
          if (se0_q_) {
            cnt_d_ = (cnt_q_ + 1) & Params::kCntMask;
            if ((bits_of(cnt_q_, 5, 5) != 0)) {
              bus_reset_d_ = true;  // 2.5 us < TDETRST = 2.67 us
            }
          }
          break;
        case kStDetach:
          bus_reset_d_ = true;
          if (!usb_detach.read()) {
            state_d_ = kStDetached;
          }
          break;
        default:
          state_d_ = kStReset;
          break;
      }
    }

    // ---- receive FSM ----------------------------------------------------
    const std::uint8_t cur = static_cast<std::uint8_t>((nrzi_q_ >> 2) & 0x3u);
    const std::uint8_t prev = static_cast<std::uint8_t>(nrzi_q_ & 0x3u);
    rx_state_d_ = rx_state_q_;
    shift_register_d_ = 0x100;
    rx_data_d_ = rx_data_q_;
    stuffing_cnt_d_ = 0;
    rx_valid_ = false;
    rx_err_ = false;
    rx_eop_ = false;

    if (!rx_en_q_) {
      rx_state_d_ = kRxIdle;
    } else {
      switch (rx_state_q_) {
        case kRxIdle:
          if (prev == kDj && cur == kDk) {
            rx_state_d_ = kRxSync;
          }
          break;
        case kRxSync:
          if (cur == kSe1 || cur == kSe0) {
            rx_state_d_ = kRxIdle;
          } else if (prev == cur) {
            if (((shift_register_q_ >> 3) & 0x3Fu) == 0 && cur == kDk) {
              rx_state_d_ = kRxData;
              stuffing_cnt_d_ = static_cast<std::uint16_t>((stuffing_cnt_q_ + 1) & 0x7u);
            } else {
              rx_state_d_ = kRxIdle;
            }
          } else {
            shift_register_d_ = static_cast<std::uint16_t>((shift_register_q_ >> 1) & 0xFFu);
          }
          break;
        case kRxData:
          if (cur == kSe1) {
            rx_state_d_ = kRxErr;
          } else if (cur == kSe0) {
            // 1 or 2 SE0s for EOP (USB2.0 Tab.7-2); dribble bit (Fig.7-33).
            if (shift_register_q_ == 0x180) {
              rx_state_d_ = kRxEop;
            } else if ((shift_register_q_ & 1u) != 0 && stuffing_cnt_q_ != 6) {
              shift_register_d_ = 0x180;
              rx_data_d_ = static_cast<std::uint16_t>((shift_register_q_ >> 1) & 0xFFu);
              rx_valid_ = true;
            } else {
              rx_state_d_ = kRxErr;
            }
          } else if (prev == kSe0) {
            rx_state_d_ = kRxErr;
          } else if (stuffing_cnt_q_ == 6) {
            if (prev == cur) {
              rx_state_d_ = kRxErr;
            } else {
              shift_register_d_ = shift_register_q_;
            }
          } else {
            std::uint16_t srd = 0x100;
            if (prev == cur) {
              srd |= 0x100;  // shift_register_d[8] = 1'b1
              stuffing_cnt_d_ = static_cast<std::uint16_t>((stuffing_cnt_q_ + 1) & 0x7u);
            } else {
              srd = static_cast<std::uint16_t>(srd & ~0x100u);
            }
            if ((shift_register_q_ & 1u) != 0) {
              srd = static_cast<std::uint16_t>((srd & 0x100u) | 0x80u);
              rx_data_d_ = static_cast<std::uint16_t>((shift_register_q_ >> 1) & 0xFFu);
              rx_valid_ = true;
            } else {
              srd = static_cast<std::uint16_t>((srd & 0x100u) |
                                               ((shift_register_q_ >> 1) & 0xFFu));
            }
            shift_register_d_ = srd;
          }
          break;
        case kRxEop:
          if (cur == kDj) {
            rx_state_d_ = kRxIdle;
            rx_eop_ = true;
          } else {
            rx_state_d_ = kRxErr;
          }
          break;
        case kRxErr:
          rx_state_d_ = kRxIdle;
          rx_err_ = true;
          break;
        default:
          rx_state_d_ = kRxErr;
          break;
      }
    }
  }

  void update_regs() {
    // Pre-edge snapshots: several registers below are read by the same edge.
    const bool stable = (((dp_q_ >> 1) & 1u) == (dp_q_ & 1u)) &&
                        (((dn_q_ >> 1) & 1u) == (dn_q_ & 1u));
    const std::uint8_t prev_nrzi_q = nrzi_q_;
    const bool prev_enabled = state_q_ == kStEnabled;
    const bool prev_valid_q = rx_valid_q_;
    const bool prev_err_q = rx_err_q_;
    const bool prev_eop_q = rx_eop_q_;

    // Ungated: these two update on every posedge clk_i.
    dp_q_ = static_cast<std::uint8_t>(((dp_rx.read() ? 1u : 0u) << 2) | ((dp_q_ >> 1) & 0x3u));
    dn_q_ = static_cast<std::uint8_t>(((dn_rx.read() ? 1u : 0u) << 2) | ((dn_q_ >> 1) & 0x3u));
    if (stable) {
      sample_cnt_q_ = sample_cnt_q_ == Params::kBitSamples - 1 ? 0 : sample_cnt_q_ + 1;
    } else {
      sample_cnt_q_ = 0;
    }

    if (sample_clk_) {
      nrzi_q_ = static_cast<std::uint8_t>(((nrzi_ << 2) | ((prev_nrzi_q >> 2) & 0x3u)) & 0xFu);
      rx_en_q_ = rx_en.read() && prev_enabled;
      rx_state_q_ = rx_state_d_;
      shift_register_q_ = shift_register_d_;
      rx_data_q_ = rx_data_d_;
      stuffing_cnt_q_ = stuffing_cnt_d_;
      if (rx_valid_) rx_valid_q_ = true;
      if (rx_err_) rx_err_q_ = true;
      if (rx_eop_) rx_eop_q_ = true;
    }

    if (clk_gate.read()) {
      se0_q_ = (prev_nrzi_q & 0x3u) == kSe0 && ((prev_nrzi_q >> 2) & 0x3u) == kSe0;
      cnt_q_ = cnt_d_;
      state_q_ = state_d_;
      dp_pu_q_ = dp_pu_d_;
      bus_reset_q_ = bus_reset_d_;
      if ((rx_valid_ && sample_clk_) || prev_valid_q) {
        rx_valid_qq_ = true;
        rx_valid_q_ = false;
      } else {
        rx_valid_qq_ = false;
      }
      if ((rx_err_ && sample_clk_) || prev_err_q) {
        rx_err_qq_ = true;
        rx_err_q_ = false;
      } else {
        rx_err_qq_ = false;
      }
      if ((rx_eop_ && sample_clk_) || prev_eop_q) {
        rx_eop_qq_ = true;
        rx_eop_q_ = false;
      } else {
        rx_eop_qq_ = false;
      }
    }
  }

  void drive_outputs() {
    rx_data.write(rx_data_q_);
    rx_valid.write(rx_valid_qq_);
    rx_err.write(rx_err_qq_);
    rx_ready.write(rx_valid_qq_ || rx_err_qq_ || rx_eop_qq_);
    bus_reset.write(bus_reset_q_);
    dp_pu.write(dp_pu_q_);
  }

  void eval() {
    if (!rstn.read()) {
      reset_regs();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  // ---- registers --------------------------------------------------------
  std::uint8_t dp_q_ = 0;
  std::uint8_t dn_q_ = 0;
  int sample_cnt_q_ = 0;
  std::uint8_t nrzi_q_ = 0;
  bool se0_q_ = false;
  std::uint64_t cnt_q_ = 0;
  std::uint8_t state_q_ = kStReset;
  bool dp_pu_q_ = false;
  bool bus_reset_q_ = false;
  bool rx_en_q_ = false;
  std::uint8_t rx_state_q_ = kRxIdle;
  std::uint16_t shift_register_q_ = 0x100;
  std::uint16_t rx_data_q_ = 0;
  std::uint16_t stuffing_cnt_q_ = 0;
  bool rx_valid_q_ = false;
  bool rx_err_q_ = false;
  bool rx_eop_q_ = false;
  bool rx_valid_qq_ = false;
  bool rx_err_qq_ = false;
  bool rx_eop_qq_ = false;

  // ---- combinational ----------------------------------------------------
  std::uint8_t nrzi_ = kSe0;
  bool sample_clk_ = false;
  std::uint64_t cnt_d_ = 0;
  std::uint8_t state_d_ = kStReset;
  bool dp_pu_d_ = false;
  bool bus_reset_d_ = false;
  std::uint8_t rx_state_d_ = kRxIdle;
  std::uint16_t shift_register_d_ = 0x100;
  std::uint16_t rx_data_d_ = 0;
  std::uint16_t stuffing_cnt_d_ = 0;
  bool rx_valid_ = false;
  bool rx_err_ = false;
  bool rx_eop_ = false;
};

}  // namespace usb_cdc_phy_rx
}  // namespace cbb_sc
