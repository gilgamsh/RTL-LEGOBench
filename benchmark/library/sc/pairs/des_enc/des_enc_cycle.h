// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `des_enc`.
//
// RTL:      benchmark/library/rtl/des_enc.sv
// Contract: benchmark/library/contracts/des_enc.json
//
// Cycle-accurate companion. It mirrors the RTL's generate loop stage for stage:
// 16 pipeline stages, each holding its own (L, R, C, D) slice, with the key
// schedule advanced inside the same stage. Two RTL properties are modelled
// literally because they are observable:
//
//   * ONLY stage 1 is gated by `i_valid`; stages 2..16 shift on every edge
//     regardless. A bubble therefore re-injects the last accepted input into
//     stage 1 and pushes it down the pipeline, while `valid_ff` keeps its own
//     unconditional count — `o_valid` and `o_data` desynchronise;
//   * `round_key` is built from the *next* key-schedule state (`C_nx`, `D_nx`),
//     not from the registered one.
//
// Register-transfer convention, as in every companion pair:
//   compute_comb() -> update_regs() -> drive_outputs(), one call per posedge,
//   with plain member variables as the registers.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "des_common.h"
#include "des_enc_params.h"

namespace cbb_sc {
namespace des_enc {

template <typename P = Params>
class DesEncCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_valid{"i_valid"};
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<std::uint64_t> i_key{"i_key"};
  sc_core::sc_out<bool> o_valid{"o_valid"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(DesEncCycle);
  explicit DesEncCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  static constexpr int kStages = P::kRounds;

  void reset() {
    l_reg_.fill(0);
    r_reg_.fill(0);
    c_reg_.fill(0);
    d_reg_.fill(0);
    valid_ff_ = 0;
  }

  // Combinational network, evaluated from pre-edge values.
  void compute_comb() {
    const std::uint64_t ip = des::permute(i_data.read(), des::kIP, 64, 64);
    l0_ = static_cast<std::uint32_t>(ip >> 32);
    r0_ = static_cast<std::uint32_t>(ip & 0xFFFFFFFFu);
    c0_ = static_cast<std::uint32_t>(des::permute(i_key.read(), des::kPC1C, 28, 64));
    d0_ = static_cast<std::uint32_t>(des::permute(i_key.read(), des::kPC1D, 28, 64));

    for (int i = 1; i <= kStages; ++i) {
      const std::uint32_t c_prev = (i == 1) ? c0_ : c_reg_[i - 1];
      const std::uint32_t d_prev = (i == 1) ? d0_ : d_reg_[i - 1];
      const std::uint32_t l_prev = (i == 1) ? l0_ : l_reg_[i - 1];
      const std::uint32_t r_prev = (i == 1) ? r0_ : r_reg_[i - 1];
      const int shift = des::kKeyShifts[i - 1];

      c_nx_[i] = des::rotl28(c_prev, shift);
      d_nx_[i] = des::rotl28(d_prev, shift);
      l_next_[i] = r_prev;
      r_next_[i] = des::round_f(r_prev, des::round_key(c_nx_[i], d_nx_[i])) ^
                   l_prev;
    }
  }

  // Registers are written from pre-edge values only.
  void update_regs() {
    const bool valid = i_valid.read();
    // RTL: only the stage-1 always block is wrapped in `if (i_valid)`; every
    // later stage shifts unconditionally.
    for (int i = 1; i <= kStages; ++i) {
      if (i == 1 && !valid) {
        continue;
      }
      l_reg_[i] = l_next_[i];
      r_reg_[i] = r_next_[i];
      c_reg_[i] = c_nx_[i];
      d_reg_[i] = d_nx_[i];
    }
    // RTL: `valid_ff <= {valid_ff[14:0], i_valid}` — never gated by i_valid.
    valid_ff_ = static_cast<std::uint16_t>((valid_ff_ << 1) | (valid ? 1u : 0u));
  }

  void drive_outputs() {
    const std::uint64_t last_perm =
        (static_cast<std::uint64_t>(r_reg_[kStages]) << 32) | l_reg_[kStages];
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

  std::uint32_t l0_ = 0;
  std::uint32_t r0_ = 0;
  std::uint32_t c0_ = 0;
  std::uint32_t d0_ = 0;
  std::array<std::uint32_t, kStages + 1> l_next_{};
  std::array<std::uint32_t, kStages + 1> r_next_{};
  std::array<std::uint32_t, kStages + 1> c_nx_{};
  std::array<std::uint32_t, kStages + 1> d_nx_{};

  std::array<std::uint32_t, kStages + 1> l_reg_{};
  std::array<std::uint32_t, kStages + 1> r_reg_{};
  std::array<std::uint32_t, kStages + 1> c_reg_{};
  std::array<std::uint32_t, kStages + 1> d_reg_{};
  std::uint16_t valid_ff_ = 0;
};

}  // namespace des_enc
}  // namespace cbb_sc
