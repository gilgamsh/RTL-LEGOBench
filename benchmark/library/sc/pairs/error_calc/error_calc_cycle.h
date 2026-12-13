// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `error_calc`.
//
// RTL: benchmark/library/rtl/error_calc.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "error_calc_params.h"

namespace cbb_sc {
namespace error_calc {

template <typename P = Params>
class ErrorCalcCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> data_real{"data_real"};
  sc_core::sc_in<std::uint64_t> data_imag{"data_imag"};
  sc_core::sc_in<std::uint64_t> desired_real{"desired_real"};
  sc_core::sc_in<std::uint64_t> desired_imag{"desired_imag"};
  sc_core::sc_out<std::uint64_t> error_real{"error_real"};
  sc_core::sc_out<std::uint64_t> error_imag{"error_imag"};

  SC_HAS_PROCESS(ErrorCalcCycle);
  explicit ErrorCalcCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << data_real << data_imag << desired_real << desired_imag;
  }

 private:
  void eval() {
    const std::uint64_t data_real = this->data_real.read();
    const std::uint64_t data_imag = this->data_imag.read();
    const std::uint64_t desired_real = this->desired_real.read();
    const std::uint64_t desired_imag = this->desired_imag.read();
    std::uint64_t error_real = 0;
    std::uint64_t error_imag = 0;
    const int dw = P::kDataWidth;
    const int sq_w = 2 * dw;         // DATA_SQ
    const int rad_w = sq_w + 1;      // DATA_RAD
    const int full_w = dw + rad_w;   // ERROR_FULL
    // The `desired_*` ports are declared but never read by the RTL.
    (void)desired_real;
    (void)desired_imag;
    const std::int64_t re = sign_extend(data_real, dw);
    const std::int64_t im = sign_extend(data_imag, dw);
    const std::int64_t re_sq = wrap_signed(re * re, sq_w);
    const std::int64_t im_sq = wrap_signed(im * im, sq_w);
    // 32'h04000000 is an unsigned 32-bit literal, zero-extended into 33 bits.
    const std::int64_t re_rad = wrap_signed(re_sq - 0x04000000LL, rad_w);
    const std::int64_t im_rad = wrap_signed(im_sq - 0x04000000LL, rad_w);
    const std::int64_t re_full = wrap_signed(re_rad * re, full_w);
    const std::int64_t im_full = wrap_signed(im_rad * im, full_w);
    const std::int64_t re_rnd = wrap_signed(re_full << 6, full_w);
    const std::int64_t im_rnd = wrap_signed(im_full << 6, full_w);
    error_real = static_cast<std::uint64_t>(re_rnd >> (full_w - dw)) & mask_of(dw);
    error_imag = static_cast<std::uint64_t>(im_rnd >> (full_w - dw)) & mask_of(dw);
    this->error_real.write(error_real);
    this->error_imag.write(error_imag);
  }
};

}  // namespace error_calc
}  // namespace cbb_sc
