// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `aes_ke`.
//
// RTL: benchmark/library/rtl/aes_ke.sv
//
// Cycle-accurate companion. The RTL is a single 60-word register that is
// rewritten on *every* edge (there is no enable): each cycle recomputes all 14
// four-word steps combinationally from the current register and keeps the top
// eight words (the key). Correctness therefore arrives as a wavefront — step i
// is right only from cycle i+1 after the start pulse — which is why the module
// reports done 14 cycles later. This model reproduces that literally, including
// the truncation that drops the 14th step (the register only has room for
// 15 round keys).
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_ke_params.h"

namespace cbb_sc {
namespace aes_ke {

template <typename P = Params>
class AesKeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_start{"i_start"};
  sc_core::sc_in<aes::Key256> i_key{"i_key"};
  sc_core::sc_out<bool> o_idle{"o_idle"};
  sc_core::sc_out<bool> o_done{"o_done"};
  sc_core::sc_out<ExpandedKey> o_expanded_key{"o_expanded_key"};

  SC_HAS_PROCESS(AesKeCycle);
  explicit AesKeCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  static constexpr int kWords = Params::kWords;
  static constexpr int kSteps = Params::kSteps;
  static constexpr int kKeyWords = 8;

  void reset() {
    reg_.fill(0);
    steps_ff_ = 0;
  }

  // The whole datapath is combinational in the RTL: every step sees the same
  // current register value.
  void compute_comb() {
    std::array<std::uint32_t, kKeyWords>& valid_key = valid_key_;
    if (i_start.read()) {
      const aes::Key256 key = i_key.read();
      for (int i = 0; i < kKeyWords; ++i) {
        valid_key[static_cast<std::size_t>(i)] = key.word[static_cast<std::size_t>(i)];
      }
    } else {
      for (int i = 0; i < kKeyWords; ++i) {
        valid_key[static_cast<std::size_t>(i)] = reg_[static_cast<std::size_t>(i)];
      }
    }

    aes::expansion_step(reg_, step_);
  }

  void update_regs() {
    // The RTL concatenates 14 steps into a 1920-bit register, so the last step
    // is dropped by the truncation.
    reg_ = aes::expansion_register(valid_key_, step_);
    // RTL: `key_exp_steps_ff` is 15 bits wide, so bit 14 shifts out.
    steps_ff_ = static_cast<std::uint16_t>(((steps_ff_ << 1) | (i_start.read() ? 1u : 0u)) & 0x7FFFu);
  }

  void drive_outputs() {
    ExpandedKey key;
    key.word = reg_;
    o_expanded_key.write(key);
    o_done.write(((steps_ff_ >> kSteps) & 1u) != 0);
    o_idle.write(steps_ff_ == 0);
  }

  void eval() {
    if (!rst_async_n.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::array<std::uint32_t, kWords> reg_{};
  std::array<std::uint32_t, kWords> next_{};
  std::array<std::uint32_t, 4 * kSteps> step_{};
  std::array<std::uint32_t, kKeyWords> valid_key_{};
  std::uint16_t steps_ff_ = 0;
};

}  // namespace aes_ke
}  // namespace cbb_sc
