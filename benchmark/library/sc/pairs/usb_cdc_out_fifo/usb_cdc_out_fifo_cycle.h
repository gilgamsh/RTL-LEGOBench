// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_out_fifo` (RTL module out_fifo).
//
// RTL:      benchmark/library/rtl/usb_cdc_out_fifo.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Cycle-accurate companion, ASYNCHRONOUS ACTIVE-LOW reset, `u_sync_data`
// generate branch pinned (USE_APP_CLK=0).
//
// Two write pointers: out_last_qq is where the SIE byte lands (and the pointer
// out_full_o compares against out_first_q), out_last_q is the EOP-confirmed
// one, i.e. what the application may read. The SIE's next-state block is a
// combinational always block (out_last_d/out_last_dd/out_nak_d) whose result is
// only latched on a clk_gate_i cycle with out_ready_i high.
#pragma once

#include <systemc>

#include <cstdint>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_out_fifo_params.h"

namespace cbb_sc {
namespace usb_cdc_out_fifo {

class OutFifoCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};
  sc_core::sc_in<std::uint64_t> out_data{"out_data"};
  sc_core::sc_in<bool> out_valid{"out_valid"};
  sc_core::sc_in<bool> out_err{"out_err"};
  sc_core::sc_in<bool> out_ready{"out_ready"};
  sc_core::sc_out<bool> out_empty{"out_empty"};
  sc_core::sc_out<bool> out_full{"out_full"};
  sc_core::sc_out<bool> out_nak{"out_nak"};
  sc_core::sc_in<bool> app_out_ready{"app_out_ready"};
  sc_core::sc_out<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_out<bool> app_out_valid{"app_out_valid"};

  SC_HAS_PROCESS(OutFifoCycle);
  explicit OutFifoCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
    mem_.assign(static_cast<std::size_t>(Params::kOutLength), 0);
  }

 private:
  static std::uint64_t next_ptr(std::uint64_t p) {
    return (p == static_cast<std::uint64_t>(Params::kOutLength - 1)) ? 0 : p + 1;
  }

  void reset_regs() {
    first_q_ = 0;
    last_q_ = 0;
    last_qq_ = 0;
    nak_q_ = false;
    mem_.assign(static_cast<std::size_t>(Params::kOutLength), 0);
    adq_ = 0;
    avq_ = false;
    avqq_ = false;
  }

  void compute_comb() {
    const bool gate = clk_gate.read();
    const bool ov = out_valid.read();
    const bool oe = out_err.read();
    const bool ordy = out_ready.read();
    const std::uint64_t od = out_data.read() & Params::kDataMask;
    const bool ardy = app_out_ready.read();

    // ---- SIE next-state combinational block (pre-edge values) ----
    last_d_ = last_q_;
    last_dd_ = last_qq_;
    nak_d_ = false;
    const bool full_pre = first_q_ == next_ptr(last_qq_);
    if (oe) {
      last_dd_ = last_q_;
    } else if (!ov) {
      if (nak_q_) {
        last_dd_ = last_q_;
      } else {
        last_d_ = last_qq_;
      }
    } else if (full_pre || nak_q_) {
      nak_d_ = true;
    } else {
      last_dd_ = next_ptr(last_qq_);
    }

    // ---- register updates ----
    mem_d_ = mem_;
    fq_d_ = first_q_;
    lq_d_ = last_q_;
    lqq_d_ = last_qq_;
    nakq_d_ = nak_q_;
    adq_d_ = adq_;
    avq_d_ = avq_;
    avqq_d_ = avqq_;

    // app read handshake is NOT gated by clk_gate_i
    if (ardy && avq_) {
      avq_d_ = false;
    }
    if (gate) {
      mem_d_[static_cast<std::size_t>(last_qq_)] = od;  // unconditional store
      if (ordy) {
        lq_d_ = last_d_;
        lqq_d_ = last_dd_;
        nakq_d_ = nak_d_;
      }
      // u_sync_data app side
      avqq_d_ = avq_;
      const bool out_empty_pre = (first_q_ == last_q_);
      if (!out_empty_pre) {
        if (!avq_ || (ardy && avq_)) {
          adq_d_ = mem_[static_cast<std::size_t>(first_q_)];  // app_out_data
          avq_d_ = true;
          avqq_d_ = true;
          fq_d_ = next_ptr(first_q_);
        }
      }
    }
  }

  void update_regs() {
    first_q_ = fq_d_;
    last_q_ = lq_d_;
    last_qq_ = lqq_d_;
    nak_q_ = nakq_d_;
    mem_ = mem_d_;
    adq_ = adq_d_;
    avq_ = avq_d_;
    avqq_ = avqq_d_;
  }

  void drive_outputs() {
    out_full.write(first_q_ == next_ptr(last_qq_));
    out_nak.write(nak_q_);
    out_empty.write((first_q_ == last_q_) && !avqq_);
    app_out_data.write(adq_);
    app_out_valid.write(avq_);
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

  std::uint64_t first_q_ = 0;
  std::uint64_t last_q_ = 0;
  std::uint64_t last_qq_ = 0;
  bool nak_q_ = false;
  std::vector<std::uint64_t> mem_;
  std::uint64_t adq_ = 0;
  bool avq_ = false;
  bool avqq_ = false;

  std::uint64_t last_d_ = 0;
  std::uint64_t last_dd_ = 0;
  bool nak_d_ = false;
  std::uint64_t fq_d_ = 0;
  std::uint64_t lq_d_ = 0;
  std::uint64_t lqq_d_ = 0;
  bool nakq_d_ = false;
  std::vector<std::uint64_t> mem_d_;
  std::uint64_t adq_d_ = 0;
  bool avq_d_ = false;
  bool avqq_d_ = false;
};

}  // namespace usb_cdc_out_fifo
}  // namespace cbb_sc
