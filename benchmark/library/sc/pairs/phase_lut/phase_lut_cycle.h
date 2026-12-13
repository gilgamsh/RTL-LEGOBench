// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `phase_lut`.
//
// RTL: benchmark/library/rtl/phase_lut.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "phase_lut_params.h"

namespace cbb_sc {
namespace phase_lut {

template <typename P = Params>
class PhaseLutCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_in<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_out<std::uint64_t> o_phase{"o_phase"};

  SC_HAS_PROCESS(PhaseLutCycle);
  explicit PhaseLutCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data_i << i_data_q;
  }

 private:
  void eval() {
    const std::uint64_t i_data_i = this->i_data_i.read();
    const std::uint64_t i_data_q = this->i_data_q.read();
    std::uint64_t o_phase = 0;
    // lut_index = {i_data_i, i_data_q} over all 2^(2*NBW_IN) patterns.
    const std::uint64_t idx = ((i_data_i & mask_of(P::kNbwIn)) << P::kNbwIn) |
                              (i_data_q & mask_of(P::kNbwIn));
    o_phase = kPhaseLut[idx] & mask_of(P::kNbwPhase);
    this->o_phase.write(o_phase);
  }
};

}  // namespace phase_lut
}  // namespace cbb_sc
