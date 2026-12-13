// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `Bitwise_Reduction`.
//
// RTL: benchmark/library/rtl/Bitwise_Reduction.sv
//
// The RTL is a single `always @(*)` block with no clock and no state, so M_P is
// a combinational SC_METHOD sensitive to the input port only.  The RTL's
// accumulator starts at bit 0 and the loop runs i = 1 .. BIT_COUNT-1; NAND/NOR/
// XNOR invert only the final result.  Both quirks are reproduced literally.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "Bitwise_Reduction_params.h"

namespace cbb_sc {
namespace Bitwise_Reduction {

template <typename P = Params>
class BitwiseReductionCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> input_bits{"input_bits"};
  sc_core::sc_out<std::uint64_t> reduced_bit{"reduced_bit"};

  SC_HAS_PROCESS(BitwiseReductionCycle);
  explicit BitwiseReductionCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << input_bits;
  }

 private:
  void eval() {
    const std::uint64_t bits = input_bits.read() & mask_of(P::kBitCount);
    int temp_result = static_cast<int>(bits & 1u);
    for (int i = 1; i < P::kBitCount; ++i) {
      const int bit = static_cast<int>((bits >> i) & 1u);
      switch (P::kReductionOp & 7) {
        case 0:
        case 3:
          temp_result &= bit;
          break;
        case 1:
        case 4:
          temp_result |= bit;
          break;
        case 2:
        case 5:
          temp_result ^= bit;
          break;
        default:
          temp_result &= bit;
          break;
      }
    }
    int reduced = temp_result;
    switch (P::kReductionOp & 7) {
      case 3:
      case 4:
      case 5:
        reduced = reduced ? 0 : 1;
        break;
      default:
        break;
    }
    reduced_bit.write(static_cast<std::uint64_t>(reduced) & 1u);
  }
};

}  // namespace Bitwise_Reduction
}  // namespace cbb_sc
