// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `swizzler`.
//
// RTL:      benchmark/library/rtl/swizzler.sv
// Contract: benchmark/library/contracts/swizzler_0005.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order, with plain member variables as the registers:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// Async reset is modelled by the `rst_n.neg()` sensitivity, matching the RTL's
// `negedge rst_n` in every always block.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "swizzler_params.h"

namespace cbb_sc {
namespace swizzler {

template <typename P = Params>
class SwizzlerCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_n{"rst_n"};
  sc_core::sc_in<bool> bypass{"bypass"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> swizzle_map_flat{"swizzle_map_flat"};
  sc_core::sc_in<std::uint64_t> operation_mode{"operation_mode"};
  sc_core::sc_out<std::uint64_t> data_out{"data_out"};
  sc_core::sc_out<bool> parity_error{"parity_error"};
  sc_core::sc_out<bool> invalid_mapping_error{"invalid_mapping_error"};

  SC_HAS_PROCESS(SwizzlerCycle);
  explicit SwizzlerCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_n.neg();
  }

 private:
  void reset() {
    swizzle_reg_.fill(0);
    final_reg_.fill(0);
    data_out_reg_ = 0;
    op_reg_ = 0;
    op_invalid_reg_ = false;
    invalid_stage2_ = false;
    invalid_stage3_ = false;
  }

  // Combinational wires, evaluated from the pre-edge inputs (Tn.pre).
  void compute_comb() {
    for (int g = 0; g < P::kNumLanes; ++g) {
      lane_in_[g] = (data_in.read() >> (P::kDataWidth * g)) & P::kLaneMask;
      swizzle_map_[g] =
          (swizzle_map_flat.read() >> (P::kSwizzleMapWidth * g)) & P::kMapMask;
    }
    invalid_detected_ = false;
    for (int g = 0; g < P::kNumLanes; ++g) {
      invalid_detected_ = invalid_detected_ || (swizzle_map_[g] >= P::kNumLanes);
      // The RTL indexes with the low clog2(NUM_LANES) bits of the map entry.
      const int index = static_cast<int>(swizzle_map_[g] & P::kIndexMask);
      swizzled_[g] = bypass.read() ? lane_in_[g] : lane_in_[index];
    }
  }

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    std::array<std::uint64_t, P::kNumLanes> next_swizzle = swizzled_;
    std::array<std::uint64_t, P::kNumLanes> next_final{};
    for (int i = 0; i < P::kNumLanes; ++i) {
      next_final[i] =
          reverse_bits(swizzle_reg_[i] & P::kLaneMask, P::kDataWidth);
    }
    std::uint64_t next_packed = 0;
    for (int q = 0; q < P::kNumLanes; ++q) {
      next_packed |= (final_reg_[q] & P::kLaneMask) << (P::kDataWidth * q);
    }
    const std::uint64_t next_op = operation_mode.read();

    // Sequential chain: every stage must read the PRE-edge value of the
    // previous stage, otherwise the whole chain collapses into one cycle.
    const bool prev_op_invalid = op_invalid_reg_;
    const bool prev_stage2 = invalid_stage2_;

    swizzle_reg_ = next_swizzle;
    final_reg_ = next_final;
    if (P::kRegisterOutput) {
      data_out_reg_ = next_packed;
    }
    op_reg_ = next_op;
    op_invalid_reg_ = invalid_detected_;
    invalid_stage2_ = prev_op_invalid;
    invalid_stage3_ = prev_stage2;
  }

  // Outputs are driven from the post-edge registers (Tn.post).
  void drive_outputs() {
    std::uint64_t packed = 0;
    for (int q = 0; q < P::kNumLanes; ++q) {
      packed |= (final_reg_[q] & P::kLaneMask) << (P::kDataWidth * q);
    }
    const std::uint64_t visible = P::kRegisterOutput ? data_out_reg_ : packed;
    data_out.write(visible);

    if (P::kEnableParityCheck) {
      bool computed_parity = false;
      for (int p = 0; p < P::kNumLanes; ++p) {
        const std::uint64_t lane = (visible >> (P::kDataWidth * p)) & P::kLaneMask;
        bool lane_parity = false;
        for (int b = 0; b < P::kDataWidth; ++b) {
          lane_parity ^= ((lane >> b) & 1u) != 0;
        }
        computed_parity = computed_parity || lane_parity;
      }
      parity_error.write(computed_parity);
    } else {
      parity_error.write(false);
    }

    invalid_mapping_error.write(P::kRegisterOutput ? invalid_stage3_
                                                   : invalid_stage2_);
  }

  void eval() {
    if (!rst_n.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::array<std::uint64_t, P::kNumLanes> lane_in_{};
  std::array<std::uint64_t, P::kNumLanes> swizzle_map_{};
  std::array<std::uint64_t, P::kNumLanes> swizzled_{};
  bool invalid_detected_ = false;

  std::array<std::uint64_t, P::kNumLanes> swizzle_reg_{};
  std::array<std::uint64_t, P::kNumLanes> final_reg_{};
  std::uint64_t data_out_reg_ = 0;
  std::uint64_t op_reg_ = 0;
  bool op_invalid_reg_ = false;
  bool invalid_stage2_ = false;
  bool invalid_stage3_ = false;
};

}  // namespace swizzler
}  // namespace cbb_sc
