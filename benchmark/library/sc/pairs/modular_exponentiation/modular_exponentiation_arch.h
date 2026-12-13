// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `modular_exponentiation`.
//
// RTL: benchmark/library/rtl/modular_exponentiation.sv
// Contract: contracts/low_power_channel_0001.json
//
// Square-and-multiply modular exponentiation over a flattened copy of
// modular_multiplier.  Synchronous active-high reset.  STATE_DONE holds
// done high until `start` is deasserted.  A zero modulus returns 0.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "modular_exponentiation_params.h"

namespace cbb_sc {
namespace modular_exponentiation {

struct Request {
  std::uint64_t rst = 0;
  std::uint64_t start = 0;
  std::uint64_t base = 0;
  std::uint64_t exponent = 0;
  std::uint64_t mod_val = 0;
};

struct Response {
  std::uint64_t result = 0;
  std::uint64_t done = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t state = 0;
  std::uint64_t res_reg = 0;
  std::uint64_t base_reg = 0;
  std::uint64_t exp_reg = 0;
  std::uint64_t result = 0;
  std::uint64_t done = 0;
  std::uint64_t mult_start = 0;
  std::uint64_t mult_A = 0;
  std::uint64_t mult_B = 0;
  std::uint64_t mult_mod = 0;
  std::uint64_t m_result = 0;
  std::uint64_t m_prod = 0;
  std::uint64_t m_a_reg = 0;
  std::uint64_t m_b_reg = 0;
  std::uint64_t m_count = 0;
  std::uint64_t m_busy = 0;
  std::uint64_t m_done = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "rst=" << rq.rst
     << "," "start=" << rq.start
     << "," "base=" << rq.base
     << "," "exponent=" << rq.exponent
     << "," "mod_val=" << rq.mod_val
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "result=" << rsp.result
     << "," "done=" << rsp.done
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct ModularExponentiationContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst = rq.rst;
    const std::uint64_t start = rq.start;
    const std::uint64_t base = rq.base;
    const std::uint64_t exponent = rq.exponent;
    const std::uint64_t mod_val = rq.mod_val;
    const std::uint64_t state = st.state;
    const std::uint64_t res_reg = st.res_reg;
    const std::uint64_t base_reg = st.base_reg;
    const std::uint64_t exp_reg = st.exp_reg;
    const std::uint64_t result = st.result;
    const std::uint64_t done = st.done;
    const std::uint64_t mult_start = st.mult_start;
    const std::uint64_t mult_A = st.mult_A;
    const std::uint64_t mult_B = st.mult_B;
    const std::uint64_t mult_mod = st.mult_mod;
    const std::uint64_t m_result = st.m_result;
    const std::uint64_t m_prod = st.m_prod;
    const std::uint64_t m_a_reg = st.m_a_reg;
    const std::uint64_t m_b_reg = st.m_b_reg;
    const std::uint64_t m_count = st.m_count;
    const std::uint64_t m_busy = st.m_busy;
    const std::uint64_t m_done = st.m_done;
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
    st.state = state_next;
    st.res_reg = res_reg_next;
    st.base_reg = base_reg_next;
    st.exp_reg = exp_reg_next;
    st.result = result_next;
    st.done = done_next;
    st.mult_start = mult_start_next;
    st.mult_A = mult_A_next;
    st.mult_B = mult_B_next;
    st.mult_mod = mult_mod_next;
    st.m_result = m_result_next;
    st.m_prod = m_prod_next;
    st.m_a_reg = m_a_reg_next;
    st.m_b_reg = m_b_reg_next;
    st.m_count = m_count_next;
    st.m_busy = m_busy_next;
    st.m_done = m_done_next;
    Response rsp;
    rsp.result = result_next;
    rsp.done = done_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ModularExponentiationArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(ModularExponentiationArch);
  explicit ModularExponentiationArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = ModularExponentiationContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace modular_exponentiation
}  // namespace cbb_sc
