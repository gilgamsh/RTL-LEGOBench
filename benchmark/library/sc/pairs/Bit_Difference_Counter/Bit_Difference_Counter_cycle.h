// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `Bit_Difference_Counter`.
//
// RTL: benchmark/library/rtl/Bit_Difference_Counter.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "Bit_Difference_Counter_params.h"

namespace cbb_sc {
namespace Bit_Difference_Counter {

template <typename P = Params>
class BitDifferenceCounterCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> input_A{"input_A"};
  sc_core::sc_in<std::uint64_t> input_B{"input_B"};
  sc_core::sc_out<std::uint64_t> bit_difference_count{"bit_difference_count"};

  SC_HAS_PROCESS(BitDifferenceCounterCycle);
  explicit BitDifferenceCounterCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << input_A << input_B;
  }

 private:
  void eval() {
    const std::uint64_t input_A = this->input_A.read();
    const std::uint64_t input_B = this->input_B.read();
    std::uint64_t bit_difference_count = 0;
    const std::uint64_t a = input_A & mask_of(P::kBitWidth);
    const std::uint64_t b = input_B & mask_of(P::kBitWidth);
    const std::uint64_t different_bits = (a ^ b) & mask_of(P::kBitWidth);
    // The RTL accumulates into a COUNT_WIDTH-wide register, so a Hamming
    // distance above 2^COUNT_WIDTH-1 wraps (for BIT_WIDTH = 3 the count is
    // taken modulo 4).
    int count = 0;
    for (int i = 0; i < P::kBitWidth; ++i) {
      count += static_cast<int>((different_bits >> i) & 1u);
    }
    bit_difference_count = static_cast<std::uint64_t>(count) & mask_of(P::kCountWidth);
    this->bit_difference_count.write(bit_difference_count);
  }
};

}  // namespace Bit_Difference_Counter
}  // namespace cbb_sc
