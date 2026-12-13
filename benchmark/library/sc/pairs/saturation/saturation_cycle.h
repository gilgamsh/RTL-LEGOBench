// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `saturation`.
//
// RTL: benchmark/library/rtl/saturation.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "saturation_params.h"

namespace cbb_sc {
namespace saturation {

template <typename P = Params>
class SaturationCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(SaturationCycle);
  explicit SaturationCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data;
  }

 private:
  void eval() {
    const std::uint64_t i_data = this->i_data.read();
    std::uint64_t o_data = 0;
    const int trim = P::kInWidth - P::kOutWidth;
    const std::uint64_t sign = (i_data >> (P::kInWidth - 1)) & 1u;
    if (trim == 1) {
      const std::uint64_t keep = (i_data >> (P::kOutWidth - 1)) & 1u;
      if (keep == sign) {
        o_data = i_data & mask_of(P::kOutWidth);
      } else {
        o_data = sign ? (std::uint64_t{1} << (P::kOutWidth - 1)) : (mask_of(P::kOutWidth) >> 1);
      }
    } else if (trim > 1) {
      const std::uint64_t high = (i_data >> (P::kOutWidth - 1)) & mask_of(trim);
      const std::uint64_t want = sign ? mask_of(trim) : 0;
      if (high == want) {
        o_data = i_data & mask_of(P::kOutWidth);
      } else {
        o_data = sign ? (std::uint64_t{1} << (P::kOutWidth - 1)) : (mask_of(P::kOutWidth) >> 1);
      }
    }
    this->o_data.write(o_data);
  }
};

}  // namespace saturation
}  // namespace cbb_sc
