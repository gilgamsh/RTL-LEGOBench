// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `gen_cos_sin_lut`.
//
// RTL: benchmark/library/rtl/gen_cos_sin_lut.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "gen_cos_sin_lut_params.h"

namespace cbb_sc {
namespace gen_cos_sin_lut {

template <typename P = Params>
class GenCosSinLutCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_angle{"i_angle"};
  sc_core::sc_out<std::uint64_t> o_cos{"o_cos"};
  sc_core::sc_out<std::uint64_t> o_sin{"o_sin"};

  SC_HAS_PROCESS(GenCosSinLutCycle);
  explicit GenCosSinLutCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_angle;
  }

 private:
  void eval() {
    const std::uint64_t i_angle = this->i_angle.read();
    std::uint64_t o_cos = 0;
    std::uint64_t o_sin = 0;
    // The RTL is a 128-entry case statement covering every 7-bit pattern, so
    // there is no default arm and no unassigned value.
    const std::uint64_t idx = i_angle & 0x7F;
    o_cos = kCosSinLut[idx][0];
    o_sin = kCosSinLut[idx][1];
    this->o_cos.write(o_cos);
    this->o_sin.write(o_sin);
  }
};

}  // namespace gen_cos_sin_lut
}  // namespace cbb_sc
