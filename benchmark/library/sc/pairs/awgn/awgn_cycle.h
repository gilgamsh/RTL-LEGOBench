// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `awgn`.
//
// RTL: benchmark/library/rtl/awgn.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "awgn_params.h"

namespace cbb_sc {
namespace awgn {

template <typename P = Params>
class AwgnCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> noise_index{"noise_index"};
  sc_core::sc_in<std::uint64_t> signal_in{"signal_in"};
  sc_core::sc_in<std::uint64_t> noise_scale{"noise_scale"};
  sc_core::sc_out<std::uint64_t> signal_out{"signal_out"};

  SC_HAS_PROCESS(AwgnCycle);
  explicit AwgnCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << noise_index << signal_in << noise_scale;
  }

 private:
  void eval() {
    const std::uint64_t noise_index = this->noise_index.read();
    const std::uint64_t signal_in = this->signal_in.read();
    const std::uint64_t noise_scale = this->noise_scale.read();
    std::uint64_t signal_out = 0;
    static constexpr std::int64_t kNoiseLut[16] = {
        2048, -1024, 128, -3072, 1024, -2048, 3072, -128,
        0, 512, -512, 256, -256, 768, -768, 0};
    const std::int64_t lut = kNoiseLut[noise_index & 0xF];
    const std::int64_t scale = sign_extend(noise_scale, P::kDataWidth);
    const std::int64_t signal = sign_extend(signal_in, P::kDataWidth);
    // scaled_noise is 2*DATA_WIDTH bits; the shift right is arithmetic.
    const std::int64_t scaled_noise = wrap_signed(lut * scale, 2 * P::kDataWidth);
    const std::int64_t signal_sum =
        wrap_signed(signal + (scaled_noise >> 13), 2 * P::kDataWidth);
    signal_out = static_cast<std::uint64_t>(signal_sum) & mask_of(P::kDataWidth);
    this->signal_out.write(signal_out);
  }
};

}  // namespace awgn
}  // namespace cbb_sc
