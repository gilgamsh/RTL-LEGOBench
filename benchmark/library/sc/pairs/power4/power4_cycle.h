// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `power4`.
//
// RTL: benchmark/library/rtl/power4.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "power4_params.h"

namespace cbb_sc {
namespace power4 {

template <typename P = Params>
class Power4Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_in<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_out<std::uint64_t> o_data_i{"o_data_i"};
  sc_core::sc_out<std::uint64_t> o_data_q{"o_data_q"};

  SC_HAS_PROCESS(Power4Cycle);
  explicit Power4Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  void eval() {
    const std::uint64_t rst_async_n = this->rst_async_n.read() ? 1u : 0u;
    const std::uint64_t i_data_i = this->i_data_i.read();
    const std::uint64_t i_data_q = this->i_data_q.read();
    const std::uint64_t o_data_i_reg = o_data_i_reg_;
    const std::uint64_t o_data_q_reg = o_data_q_reg_;
    std::uint64_t o_data_i_reg_next = o_data_i_reg;
    std::uint64_t o_data_q_reg_next = o_data_q_reg;
    std::uint64_t o_data_i = 0;
    std::uint64_t o_data_q = 0;
    if (rst_async_n == 0) {
      o_data_i_reg_next = 0;
      o_data_q_reg_next = 0;
    } else {
      const std::int64_t di = sign_extend(i_data_i, P::kNbwIn);
      const std::int64_t dq = sign_extend(i_data_q, P::kNbwIn);
      // NBW_SQUARE == 2*NBW_IN, so the square itself is truncated to that
      // width before the second square (RTL quirk, NBW_FOURTH would fit).
      const std::int64_t di2 = wrap_signed(di * di, P::kNbwSquare);
      const std::int64_t dq2 = wrap_signed(dq * dq, P::kNbwSquare);
      o_data_i_reg_next = static_cast<std::uint64_t>(wrap_signed(di2 * di2, P::kNbwFourth)) &
                          mask_of(P::kNbwOut);
      o_data_q_reg_next = static_cast<std::uint64_t>(wrap_signed(dq2 * dq2, P::kNbwFourth)) &
                          mask_of(P::kNbwOut);
    }
    o_data_i = o_data_i_reg_next;
    o_data_q = o_data_q_reg_next;
    o_data_i_reg_ = o_data_i_reg_next;
    o_data_q_reg_ = o_data_q_reg_next;
    this->o_data_i.write(o_data_i);
    this->o_data_q.write(o_data_q);
  }

  std::uint64_t o_data_i_reg_ = 0;
  std::uint64_t o_data_q_reg_ = 0;
};

}  // namespace power4
}  // namespace cbb_sc
