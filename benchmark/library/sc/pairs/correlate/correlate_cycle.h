// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `correlate`.
//
// RTL: benchmark/library/rtl/correlate.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "correlate_params.h"

namespace cbb_sc {
namespace correlate {

template <typename P = Params>
class CorrelateCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_in<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_in<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_in<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_out<std::uint64_t> o_sum_i{"o_sum_i"};
  sc_core::sc_out<std::uint64_t> o_sum_q{"o_sum_q"};

  SC_HAS_PROCESS(CorrelateCycle);
  explicit CorrelateCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data_i << i_data_q << i_conj_seq_i << i_conj_seq_q;
  }

 private:
  void eval() {
    const std::uint64_t i_data_i = this->i_data_i.read();
    const std::uint64_t i_data_q = this->i_data_q.read();
    const std::uint64_t i_conj_seq_i = this->i_conj_seq_i.read();
    const std::uint64_t i_conj_seq_q = this->i_conj_seq_q.read();
    std::uint64_t o_sum_i = 0;
    std::uint64_t o_sum_q = 0;
    for (int i = 0; i < P::kNsDataIn; ++i) {
      const int off = i * P::kNbwDataIn;
      const std::uint64_t ei = (off >= 64) ? 0 : ((i_data_i >> off) & mask_of(P::kNbwDataIn));
      const std::uint64_t eq = (off >= 64) ? 0 : ((i_data_q >> off) & mask_of(P::kNbwDataIn));
      const std::int64_t di = sign_extend(ei, P::kNbwDataIn);
      const std::int64_t dq = sign_extend(eq, P::kNbwDataIn);
      const std::int64_t add = wrap_signed(di + dq, P::kNbwDataIn + 1);
      const std::int64_t sub = wrap_signed(di - dq, P::kNbwDataIn + 1);
      const int si = static_cast<int>((i_conj_seq_i >> i) & 1u);
      const int sq = static_cast<int>((i_conj_seq_q >> i) & 1u);
      std::int64_t sum_i = 0;
      std::int64_t sum_q = 0;
      // sum_i/sum_q are only NBW_ADDER_TREE_IN bits wide in the RTL, so every
      // term is truncated to that width.
      switch ((si << 1) | sq) {
        case 0b00: sum_i = sub;  sum_q = add;  break;
        case 0b01: sum_i = add;  sum_q = -sub; break;
        case 0b10: sum_i = -add; sum_q = sub;  break;
        default:   sum_i = -sub; sum_q = -add; break;
      }
      o_sum_i |= (static_cast<std::uint64_t>(wrap_signed(sum_i, P::kNbwAdderTreeIn)) &
                  mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
      o_sum_q |= (static_cast<std::uint64_t>(wrap_signed(sum_q, P::kNbwAdderTreeIn)) &
                  mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
    }
    this->o_sum_i.write(o_sum_i);
    this->o_sum_q.write(o_sum_q);
  }
};

}  // namespace correlate
}  // namespace cbb_sc
