// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `modular_exponentiation`.
//
// RTL: benchmark/library/rtl/modular_exponentiation.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "modular_exponentiation_params.h"

namespace cbb_sc {
namespace modular_exponentiation {

template <typename P = Params>
class ModularExponentiationCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> start{"start"};
  sc_core::sc_in<std::uint64_t> base{"base"};
  sc_core::sc_in<std::uint64_t> exponent{"exponent"};
  sc_core::sc_in<std::uint64_t> mod_val{"mod_val"};
  sc_core::sc_out<std::uint64_t> result{"result"};
  sc_core::sc_out<std::uint64_t> done{"done"};

  SC_HAS_PROCESS(ModularExponentiationCycle);
  explicit ModularExponentiationCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void eval() {
    const std::uint64_t rst = this->rst.read() ? 1u : 0u;
    const std::uint64_t start = this->start.read();
    const std::uint64_t base = this->base.read();
    const std::uint64_t exponent = this->exponent.read();
    const std::uint64_t mod_val = this->mod_val.read();
    const std::uint64_t state = state_;
    const std::uint64_t res_reg = res_reg_;
    const std::uint64_t base_reg = base_reg_;
    const std::uint64_t exp_reg = exp_reg_;
    const std::uint64_t result = result_;
    const std::uint64_t done = done_;
    const std::uint64_t mult_start = mult_start_;
    const std::uint64_t mult_A = mult_A_;
    const std::uint64_t mult_B = mult_B_;
    const std::uint64_t mult_mod = mult_mod_;
    const std::uint64_t m_result = m_result_;
    const std::uint64_t m_prod = m_prod_;
    const std::uint64_t m_a_reg = m_a_reg_;
    const std::uint64_t m_b_reg = m_b_reg_;
    const std::uint64_t m_count = m_count_;
    const std::uint64_t m_busy = m_busy_;
    const std::uint64_t m_done = m_done_;
    std::uint64_t state_next = state;
    std::uint64_t res_reg_next = res_reg;
    std::uint64_t base_reg_next = base_reg;
    std::uint64_t exp_reg_next = exp_reg;
    std::uint64_t result_next = result;
    std::uint64_t done_next = done;
    std::uint64_t mult_start_next = mult_start;
    std::uint64_t mult_A_next = mult_A;
    std::uint64_t mult_B_next = mult_B;
    std::uint64_t mult_mod_next = mult_mod;
    std::uint64_t m_result_next = m_result;
    std::uint64_t m_prod_next = m_prod;
    std::uint64_t m_a_reg_next = m_a_reg;
    std::uint64_t m_b_reg_next = m_b_reg;
    std::uint64_t m_count_next = m_count;
    std::uint64_t m_busy_next = m_busy;
    std::uint64_t m_done_next = m_done;
    const std::uint64_t mod_v = mod_val & mask_of(P::kWidth);
    auto add_mod = [&](std::uint64_t left, std::uint64_t right, std::uint64_t modulus) {
      std::uint64_t sum = ((left & mask_of(P::kWidth)) + (right & mask_of(P::kWidth))) &
                          mask_of(P::kWidth + 1);
      const std::uint64_t wide_mod = modulus & mask_of(P::kWidth + 1);
      if (sum >= wide_mod) sum = (sum - wide_mod) & mask_of(P::kWidth + 1);
      return sum & mask_of(P::kWidth);
    };

    // ---- modular_multiplier instance.  Its inputs are the FSM's registers, so
    // the instance samples their PRE-edge values, exactly as in the RTL.
    const std::uint64_t inst_mod = mult_mod & mask_of(P::kWidth);
    if (rst != 0) {
      m_result_next = 0; m_prod_next = 0; m_a_reg_next = 0; m_b_reg_next = 0;
      m_count_next = 0; m_busy_next = 0; m_done_next = 0;
    } else if ((mult_start != 0) && (m_busy == 0)) {
      if (inst_mod == 0) {
        m_result_next = 0;
        m_busy_next = 0;
        m_done_next = 1;
      } else {
        m_busy_next = 1;
        m_a_reg_next = ((mult_A & mask_of(P::kWidth)) % inst_mod) & mask_of(P::kWidth);
        m_b_reg_next = mult_B & mask_of(P::kWidth);
        m_prod_next = 0;
        m_count_next = static_cast<std::uint64_t>(P::kWidth) & mask_of(P::kCountWidth);
        m_done_next = 0;
      }
    } else if (m_busy != 0) {
      if (m_count > 0) {
        m_prod_next = ((m_b_reg & 1u) != 0) ? add_mod(m_prod, m_a_reg, inst_mod) : m_prod;
        m_a_reg_next = add_mod(m_a_reg, m_a_reg, inst_mod);
        m_b_reg_next = (m_b_reg >> 1) & mask_of(P::kWidth);
        m_count_next = (m_count - 1) & mask_of(P::kCountWidth);
      } else {
        m_result_next = m_prod;
        m_done_next = 1;
        m_busy_next = 0;
      }
    } else {
      m_done_next = 0;
    }

    // ---- square-and-multiply FSM, using the instance's PRE-edge outputs.
    const std::uint64_t mult_result_v = m_result;
    const std::uint64_t mult_done_v = m_done;
    if (rst != 0) {
      state_next = 0; res_reg_next = 0; base_reg_next = 0; exp_reg_next = 0;
      result_next = 0; done_next = 0; mult_start_next = 0;
    } else {
      switch (state & 7u) {
        case 0:  // STATE_IDLE
          done_next = 0;
          if (start != 0) state_next = 1;
          break;
        case 1:  // STATE_INIT
          res_reg_next = 1;
          base_reg_next = (mod_v == 0) ? 0 : ((base & mask_of(P::kWidth)) % mod_v);
          exp_reg_next = exponent & mask_of(P::kWidth);
          state_next = 2;
          break;
        case 2:  // STATE_CHECK
          if (mod_v == 0) {
            result_next = 0;
            state_next = 7;
          } else if (exp_reg == 0) {
            result_next = ((base_reg == 0) && (mod_v == 1)) ? 0 : res_reg;
            state_next = 7;
          } else if ((exp_reg & 1u) != 0) {
            mult_A_next = res_reg;
            mult_B_next = base_reg;
            mult_mod_next = mod_val & mask_of(P::kWidth);
            mult_start_next = 1;
            state_next = 3;
          } else {
            state_next = 4;
          }
          break;
        case 3:  // STATE_WAIT_RESULT
          mult_start_next = 0;
          if (mult_done_v != 0) {
            res_reg_next = mult_result_v;
            state_next = 4;
          }
          break;
        case 4:  // STATE_MULT_BASE
          mult_A_next = base_reg;
          mult_B_next = base_reg;
          mult_mod_next = mod_val & mask_of(P::kWidth);
          mult_start_next = 1;
          state_next = 5;
          break;
        case 5:  // STATE_WAIT_BASE
          mult_start_next = 0;
          if (mult_done_v != 0) {
            base_reg_next = mult_result_v;
            state_next = 6;
          }
          break;
        case 6:  // STATE_SHIFT
          exp_reg_next = (exp_reg >> 1) & mask_of(P::kWidth);
          state_next = 2;
          break;
        case 7:  // STATE_DONE
          done_next = 1;
          if (start == 0) state_next = 0;
          break;
        default:
          state_next = 0;
          break;
      }
    }
    state_ = state_next;
    res_reg_ = res_reg_next;
    base_reg_ = base_reg_next;
    exp_reg_ = exp_reg_next;
    result_ = result_next;
    done_ = done_next;
    mult_start_ = mult_start_next;
    mult_A_ = mult_A_next;
    mult_B_ = mult_B_next;
    mult_mod_ = mult_mod_next;
    m_result_ = m_result_next;
    m_prod_ = m_prod_next;
    m_a_reg_ = m_a_reg_next;
    m_b_reg_ = m_b_reg_next;
    m_count_ = m_count_next;
    m_busy_ = m_busy_next;
    m_done_ = m_done_next;
    this->result.write(result_next);
    this->done.write(done_next);
  }

  std::uint64_t state_ = 0;
  std::uint64_t res_reg_ = 0;
  std::uint64_t base_reg_ = 0;
  std::uint64_t exp_reg_ = 0;
  std::uint64_t result_ = 0;
  std::uint64_t done_ = 0;
  std::uint64_t mult_start_ = 0;
  std::uint64_t mult_A_ = 0;
  std::uint64_t mult_B_ = 0;
  std::uint64_t mult_mod_ = 0;
  std::uint64_t m_result_ = 0;
  std::uint64_t m_prod_ = 0;
  std::uint64_t m_a_reg_ = 0;
  std::uint64_t m_b_reg_ = 0;
  std::uint64_t m_count_ = 0;
  std::uint64_t m_busy_ = 0;
  std::uint64_t m_done_ = 0;
};

}  // namespace modular_exponentiation
}  // namespace cbb_sc
