// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `des_dec`.
//
// RTL:      benchmark/library/rtl/des_dec.sv
// Contract: benchmark/library/contracts/des_dec.json
//
// Cycle-accurate companion, mirroring the RTL's generate loop stage for stage.
// The RTL runs the key schedule backwards (`C_ff[j+1]`, right rotations) and
// swaps the halves at the input instead of at the output, so the pipeline is
// the mirror image of `des_enc`'s. Two RTL properties are modelled literally:
//
//   * ONLY the first stage (index 15) is gated by `i_valid`; stages 14..0 shift
//     on every edge regardless;
//   * `round_key` is built from the stage's *input* key state (`perm_ch`), not
//     from the state it writes into its own registers.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "des_common.h"
#include "des_dec_params.h"

namespace cbb_sc {
namespace des_dec {

template <typename P = Params>
class DesDecCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_valid{"i_valid"};
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<std::uint64_t> i_key{"i_key"};
  sc_core::sc_out<bool> o_valid{"o_valid"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(DesDecCycle);
  explicit DesDecCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  static constexpr int kStages = P::kRounds;  // registers are indexed 0..15
  static constexpr int kFirst = kStages - 1;

  void reset() {
    l_reg_.fill(0);
    r_reg_.fill(0);
    c_reg_.fill(0);
    d_reg_.fill(0);
    valid_ff_ = 0;
  }

  void compute_comb() {
    const std::uint64_t ip = des::permute(i_data.read(), des::kIP, 64, 64);
    // RTL: R16 takes the IP half that `des_enc` would call L0, and vice versa.
    r16_ = static_cast<std::uint32_t>(ip >> 32);
    l16_ = static_cast<std::uint32_t>(ip & 0xFFFFFFFFu);
    c16_ = static_cast<std::uint32_t>(des::permute(i_key.read(), des::kPC1C, 28, 64));
    d16_ = static_cast<std::uint32_t>(des::permute(i_key.read(), des::kPC1D, 28, 64));

    for (int j = kFirst; j >= 0; --j) {
      const bool first = (j == kFirst);
      const std::uint32_t c_prev = first ? c16_ : c_reg_[j + 1];
      const std::uint32_t d_prev = first ? d16_ : d_reg_[j + 1];
      const std::uint32_t l_prev = first ? l16_ : l_reg_[j + 1];
      const std::uint32_t r_prev = first ? r16_ : r_reg_[j + 1];
      // RTL: right rotation by 1 when j is 15, 1 or 8, else by 2.
      const int shift = (j == kFirst || j == 1 || j == 8) ? 1 : 2;

      c_nx_[j] = des::rotr28(c_prev, shift);
      d_nx_[j] = des::rotr28(d_prev, shift);
      l_next_[j] = des::round_f(l_prev, des::round_key(c_prev, d_prev)) ^ r_prev;
      r_next_[j] = l_prev;
    }
  }

  void update_regs() {
    const bool valid = i_valid.read();
    for (int j = kFirst; j >= 0; --j) {
      if (j == kFirst && !valid) {
        continue;  // RTL: only the first stage is gated by i_valid
      }
      l_reg_[j] = l_next_[j];
      r_reg_[j] = r_next_[j];
      c_reg_[j] = c_nx_[j];
      d_reg_[j] = d_nx_[j];
    }
    valid_ff_ = static_cast<std::uint16_t>((valid_ff_ << 1) | (valid ? 1u : 0u));
  }

  void drive_outputs() {
    const std::uint64_t last_perm =
        (static_cast<std::uint64_t>(l_reg_[0]) << 32) | r_reg_[0];
    o_data.write(des::permute(last_perm, des::kFP, 64, 64));
    o_valid.write(((valid_ff_ >> (kStages - 1)) & 1u) != 0);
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

  std::uint32_t l16_ = 0;
  std::uint32_t r16_ = 0;
  std::uint32_t c16_ = 0;
  std::uint32_t d16_ = 0;
  std::array<std::uint32_t, kStages> l_next_{};
  std::array<std::uint32_t, kStages> r_next_{};
  std::array<std::uint32_t, kStages> c_nx_{};
  std::array<std::uint32_t, kStages> d_nx_{};

  std::array<std::uint32_t, kStages> l_reg_{};
  std::array<std::uint32_t, kStages> r_reg_{};
  std::array<std::uint32_t, kStages> c_reg_{};
  std::array<std::uint32_t, kStages> d_reg_{};
  std::uint16_t valid_ff_ = 0;
};

}  // namespace des_dec
}  // namespace cbb_sc
