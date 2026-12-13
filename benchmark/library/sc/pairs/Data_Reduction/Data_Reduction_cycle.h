// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `Data_Reduction`.
//
// RTL: benchmark/library/rtl/Data_Reduction.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "Data_Reduction_params.h"

namespace cbb_sc {
namespace Data_Reduction {

template <typename P = Params>
class DataReductionCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> reduced_data_out{"reduced_data_out"};

  SC_HAS_PROCESS(DataReductionCycle);
  explicit DataReductionCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << data_in;
  }

 private:
  void eval() {
    const std::uint64_t data_in = this->data_in.read();
    std::uint64_t reduced_data_out = 0;
    const std::uint64_t bits = data_in & mask_of(P::kTotalInputWidth);
    // One Bitwise_Reduction instance per output bit; it reduces bit `b` of every
    // DATA_WIDTH-wide element, with element 0 as the accumulator seed.
    for (int b = 0; b < P::kDataWidth; ++b) {
      int acc = 0;
      for (int d = 0; d < P::kDataCount; ++d) {
        const int bit = static_cast<int>((bits >> (d * P::kDataWidth + b)) & 1u);
        if (d == 0) {
          acc = bit;
          continue;
        }
        switch (P::kReductionOp & 7) {
          case 0: case 3: acc &= bit; break;
          case 1: case 4: acc |= bit; break;
          case 2: case 5: acc ^= bit; break;
          default: acc &= bit; break;
        }
      }
      switch (P::kReductionOp & 7) {
        case 3: case 4: case 5: acc = acc ? 0 : 1; break;
        default: break;
      }
      reduced_data_out |= static_cast<std::uint64_t>(acc & 1) << b;
    }
    this->reduced_data_out.write(reduced_data_out);
  }
};

}  // namespace Data_Reduction
}  // namespace cbb_sc
