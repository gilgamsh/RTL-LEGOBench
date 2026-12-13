// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `modular_multiplier`.
//
// RTL: benchmark/library/rtl/modular_multiplier.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "modular_multiplier_params.h"

namespace cbb_sc {
namespace modular_multiplier {

template <typename P = Params>
class ModularMultiplierCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> start{"start"};
  sc_core::sc_in<std::uint64_t> A{"A"};
  sc_core::sc_in<std::uint64_t> B{"B"};
  sc_core::sc_in<std::uint64_t> mod_val{"mod_val"};
  sc_core::sc_out<std::uint64_t> result{"result"};
  sc_core::sc_out<std::uint64_t> done{"done"};

  SC_HAS_PROCESS(ModularMultiplierCycle);
  explicit ModularMultiplierCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void eval() {
    const std::uint64_t rst = this->rst.read() ? 1u : 0u;
    const std::uint64_t start = this->start.read();
    const std::uint64_t A = this->A.read();
    const std::uint64_t B = this->B.read();
    const std::uint64_t mod_val = this->mod_val.read();
    const std::uint64_t result = result_;
    const std::uint64_t prod = prod_;
    const std::uint64_t a_reg = a_reg_;
    const std::uint64_t b_reg = b_reg_;
    const std::uint64_t count = count_;
    const std::uint64_t busy = busy_;
    const std::uint64_t done = done_;
    std::uint64_t result_next = result;
    std::uint64_t prod_next = prod;
    std::uint64_t a_reg_next = a_reg;
    std::uint64_t b_reg_next = b_reg;
    std::uint64_t count_next = count;
    std::uint64_t busy_next = busy;
    std::uint64_t done_next = done;
    const std::uint64_t A_v = A & mask_of(P::kWidth);
    const std::uint64_t B_v = B & mask_of(P::kWidth);
    const std::uint64_t mod_v = mod_val & mask_of(P::kWidth);
    auto add_mod = [&](std::uint64_t left, std::uint64_t right, std::uint64_t modulus) {
      // sum/wide_modulus are WIDTH+1 bits; one conditional subtract.
      std::uint64_t sum = ((left & mask_of(P::kWidth)) + (right & mask_of(P::kWidth))) &
                          mask_of(P::kWidth + 1);
      const std::uint64_t wide_mod = modulus & mask_of(P::kWidth + 1);
      if (sum >= wide_mod) sum = (sum - wide_mod) & mask_of(P::kWidth + 1);
      return sum & mask_of(P::kWidth);
    };

    if (rst != 0) {
      result_next = 0;
      prod_next = 0;
      a_reg_next = 0;
      b_reg_next = 0;
      count_next = 0;
      busy_next = 0;
      done_next = 0;
    } else if ((start != 0) && (busy == 0)) {
      if (mod_v == 0) {
        // RTL special case: a zero modulus short-circuits to result 0, done.
        result_next = 0;
        busy_next = 0;
        done_next = 1;
      } else {
        busy_next = 1;
        a_reg_next = (A_v % mod_v) & mask_of(P::kWidth);
        b_reg_next = B_v;
        prod_next = 0;
        count_next = static_cast<std::uint64_t>(P::kWidth) & mask_of(P::kCountWidth);
        done_next = 0;
      }
    } else if (busy != 0) {
      if (count > 0) {
        // Double-and-add: conditionally accumulate, then double the multiplicand.
        prod_next = ((b_reg & 1u) != 0) ? add_mod(prod, a_reg, mod_v) : prod;
        a_reg_next = add_mod(a_reg, a_reg, mod_v);
        b_reg_next = (b_reg >> 1) & mask_of(P::kWidth);
        count_next = (count - 1) & mask_of(P::kCountWidth);
      } else {
        result_next = prod;
        done_next = 1;
        busy_next = 0;
      }
    } else {
      done_next = 0;
    }
    result_ = result_next;
    prod_ = prod_next;
    a_reg_ = a_reg_next;
    b_reg_ = b_reg_next;
    count_ = count_next;
    busy_ = busy_next;
    done_ = done_next;
    this->result.write(result_next);
    this->done.write(done_next);
  }

  std::uint64_t result_ = 0;
  std::uint64_t prod_ = 0;
  std::uint64_t a_reg_ = 0;
  std::uint64_t b_reg_ = 0;
  std::uint64_t count_ = 0;
  std::uint64_t busy_ = 0;
  std::uint64_t done_ = 0;
};

}  // namespace modular_multiplier
}  // namespace cbb_sc
