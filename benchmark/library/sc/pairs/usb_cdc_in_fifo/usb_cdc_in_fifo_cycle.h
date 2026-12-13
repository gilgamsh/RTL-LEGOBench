// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_in_fifo` (RTL module in_fifo).
//
// RTL:      benchmark/library/rtl/usb_cdc_in_fifo.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset and the
// `u_sync_data` generate branch pinned (USE_APP_CLK=0), so every register is in
// the clk_i domain.
//
//   Tn.pre  : clk_gate_i, the SIE handshake and every register are sampled
//   Tn.edge : the pointer / memory registers commit; the *app* side is NOT
//             gated, it commits on every posedge
//   Tn.post : in_data_o / in_valid_o / in_full_o / in_empty_o / app_in_ready_o
//             are combinational reads of the post-edge registers
//
// Two pointers live in each direction: in_first_q is the ACK-confirmed read
// pointer, in_first_qq the presented one; in_last_q is the write pointer,
// in_last_qq the presented write pointer (it only catches up on an in_ready_i
// cycle). in_full_o uses the confirmed pair, in_valid_o the presented pair.
#pragma once

#include <systemc>

#include <cstdint>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_in_fifo_params.h"

namespace cbb_sc {
namespace usb_cdc_in_fifo {

class InFifoCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};
  sc_core::sc_in<std::uint64_t> app_in_data{"app_in_data"};
  sc_core::sc_in<bool> app_in_valid{"app_in_valid"};
  sc_core::sc_out<bool> app_in_ready{"app_in_ready"};
  sc_core::sc_in<bool> in_req{"in_req"};
  sc_core::sc_in<bool> in_ready{"in_ready"};
  sc_core::sc_in<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_out<bool> in_empty{"in_empty"};
  sc_core::sc_out<bool> in_full{"in_full"};
  sc_core::sc_out<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> in_valid{"in_valid"};

  SC_HAS_PROCESS(InFifoCycle);
  explicit InFifoCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
    mem_.assign(static_cast<std::size_t>(Params::kInLength), 0);
  }

 private:
  static std::uint64_t next_ptr(std::uint64_t p) {
    return (p == static_cast<std::uint64_t>(Params::kInLength - 1)) ? 0 : p + 1;
  }

  void reset_regs() {
    first_q_ = 0;
    first_qq_ = 0;
    last_q_ = 0;
    last_qq_ = 0;
    mem_.assign(static_cast<std::size_t>(Params::kInLength), 0);
    data_q_ = 0;
    valid_q_ = false;
    valid_qq_ = false;
    ready_q_ = false;
  }

  // in_full is combinational off the *confirmed* pointers.
  bool full_from(std::uint64_t first_q, std::uint64_t last_q) const {
    return first_q == next_ptr(last_q);
  }

  void compute_comb() {
    const bool gate = clk_gate.read();
    const bool irq = in_req.read();
    const bool irdy = in_ready.read();
    const bool iack = in_data_ack.read();
    const bool av = app_in_valid.read();
    const std::uint64_t ad = app_in_data.read() & Params::kDataMask;

    // ---- block 1: confirmed / presented read pointers (gated) ----
    fq_d_ = first_q_;
    fqq_d_ = first_qq_;
    if (gate && irdy) {
      if (irq) {
        fqq_d_ = first_q_;  // retry one more time if in_first_q wasn't updated
      } else if (iack) {
        fq_d_ = first_qq_;
      } else {
        fqq_d_ = next_ptr(first_qq_);
      }
    }

    // ---- block 2: write pointer + app staging (app side NOT gated) ----
    mem_d_ = mem_;
    lq_d_ = last_q_;
    lqq_d_ = last_qq_;
    dq_d_ = data_q_;
    vq_d_ = valid_q_;
    vqq_d_ = valid_qq_;
    rq_d_ = ready_q_;

    const bool full_pre = full_from(first_q_, last_q_);
    if (gate) {
      mem_d_[static_cast<std::size_t>(last_q_)] = data_q_;
      vqq_d_ = valid_q_;
      if (irdy) {
        lqq_d_ = last_q_;
      }
      if (!full_pre && valid_qq_) {
        vq_d_ = false;
        vqq_d_ = false;
        rq_d_ = true;
        lq_d_ = next_ptr(last_q_);
        if (irdy) {
          lqq_d_ = next_ptr(last_q_);
        }
      }
    }
    if (!valid_q_) {
      rq_d_ = true;
    }
    if (av && ready_q_) {  // pre-edge app_in_ready_q
      dq_d_ = ad;
      vq_d_ = true;
      if (gate) {
        vqq_d_ = true;
      }
      rq_d_ = false;
    }
  }

  void update_regs() {
    first_q_ = fq_d_;
    first_qq_ = fqq_d_;
    last_q_ = lq_d_;
    last_qq_ = lqq_d_;
    mem_ = mem_d_;
    data_q_ = dq_d_;
    valid_q_ = vq_d_;
    valid_qq_ = vqq_d_;
    ready_q_ = rq_d_;
  }

  void drive_outputs() {
    in_data.write(mem_[static_cast<std::size_t>(first_qq_)]);
    in_valid.write(first_qq_ != last_qq_);
    in_full.write(full_from(first_q_, last_q_));
    in_empty.write((first_q_ == last_q_) && !valid_qq_);
    app_in_ready.write(ready_q_);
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
  std::uint64_t first_qq_ = 0;
  std::uint64_t last_q_ = 0;
  std::uint64_t last_qq_ = 0;
  std::vector<std::uint64_t> mem_;
  std::uint64_t data_q_ = 0;
  bool valid_q_ = false;
  bool valid_qq_ = false;
  bool ready_q_ = false;

  std::uint64_t fq_d_ = 0;
  std::uint64_t fqq_d_ = 0;
  std::uint64_t lq_d_ = 0;
  std::uint64_t lqq_d_ = 0;
  std::vector<std::uint64_t> mem_d_;
  std::uint64_t dq_d_ = 0;
  bool vq_d_ = false;
  bool vqq_d_ = false;
  bool rq_d_ = false;
};

}  // namespace usb_cdc_in_fifo
}  // namespace cbb_sc
