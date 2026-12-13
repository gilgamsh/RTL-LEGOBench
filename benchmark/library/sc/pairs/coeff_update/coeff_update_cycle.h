// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `coeff_update`.
//
// RTL: benchmark/library/rtl/coeff_update.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "coeff_update_params.h"

namespace cbb_sc {
namespace coeff_update {

template <typename P = Params>
class CoeffUpdateCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_n{"rst_n"};
  sc_core::sc_in<std::uint64_t> error_real{"error_real"};
  sc_core::sc_in<std::uint64_t> error_imag{"error_imag"};
  sc_core::sc_in<std::uint64_t> data_real_0{"data_real_0"};
  sc_core::sc_in<std::uint64_t> data_real_1{"data_real_1"};
  sc_core::sc_in<std::uint64_t> data_real_2{"data_real_2"};
  sc_core::sc_in<std::uint64_t> data_real_3{"data_real_3"};
  sc_core::sc_in<std::uint64_t> data_real_4{"data_real_4"};
  sc_core::sc_in<std::uint64_t> data_real_5{"data_real_5"};
  sc_core::sc_in<std::uint64_t> data_real_6{"data_real_6"};
  sc_core::sc_in<std::uint64_t> data_imag_0{"data_imag_0"};
  sc_core::sc_in<std::uint64_t> data_imag_1{"data_imag_1"};
  sc_core::sc_in<std::uint64_t> data_imag_2{"data_imag_2"};
  sc_core::sc_in<std::uint64_t> data_imag_3{"data_imag_3"};
  sc_core::sc_in<std::uint64_t> data_imag_4{"data_imag_4"};
  sc_core::sc_in<std::uint64_t> data_imag_5{"data_imag_5"};
  sc_core::sc_in<std::uint64_t> data_imag_6{"data_imag_6"};
  sc_core::sc_out<std::uint64_t> coeff_real_0{"coeff_real_0"};
  sc_core::sc_out<std::uint64_t> coeff_real_1{"coeff_real_1"};
  sc_core::sc_out<std::uint64_t> coeff_real_2{"coeff_real_2"};
  sc_core::sc_out<std::uint64_t> coeff_real_3{"coeff_real_3"};
  sc_core::sc_out<std::uint64_t> coeff_real_4{"coeff_real_4"};
  sc_core::sc_out<std::uint64_t> coeff_real_5{"coeff_real_5"};
  sc_core::sc_out<std::uint64_t> coeff_real_6{"coeff_real_6"};
  sc_core::sc_out<std::uint64_t> coeff_imag_0{"coeff_imag_0"};
  sc_core::sc_out<std::uint64_t> coeff_imag_1{"coeff_imag_1"};
  sc_core::sc_out<std::uint64_t> coeff_imag_2{"coeff_imag_2"};
  sc_core::sc_out<std::uint64_t> coeff_imag_3{"coeff_imag_3"};
  sc_core::sc_out<std::uint64_t> coeff_imag_4{"coeff_imag_4"};
  sc_core::sc_out<std::uint64_t> coeff_imag_5{"coeff_imag_5"};
  sc_core::sc_out<std::uint64_t> coeff_imag_6{"coeff_imag_6"};

  SC_HAS_PROCESS(CoeffUpdateCycle);
  explicit CoeffUpdateCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
    sensitive << clk.pos() << rst_n.neg();
  }

 private:
  void eval() {
    const std::uint64_t rst_n = this->rst_n.read() ? 1u : 0u;
    const std::uint64_t error_real = this->error_real.read();
    const std::uint64_t error_imag = this->error_imag.read();
    const std::uint64_t data_real_0 = this->data_real_0.read();
    const std::uint64_t data_real_1 = this->data_real_1.read();
    const std::uint64_t data_real_2 = this->data_real_2.read();
    const std::uint64_t data_real_3 = this->data_real_3.read();
    const std::uint64_t data_real_4 = this->data_real_4.read();
    const std::uint64_t data_real_5 = this->data_real_5.read();
    const std::uint64_t data_real_6 = this->data_real_6.read();
    const std::uint64_t data_imag_0 = this->data_imag_0.read();
    const std::uint64_t data_imag_1 = this->data_imag_1.read();
    const std::uint64_t data_imag_2 = this->data_imag_2.read();
    const std::uint64_t data_imag_3 = this->data_imag_3.read();
    const std::uint64_t data_imag_4 = this->data_imag_4.read();
    const std::uint64_t data_imag_5 = this->data_imag_5.read();
    const std::uint64_t data_imag_6 = this->data_imag_6.read();
    const std::uint64_t coeff_real_0 = coeff_real_0_;
    const std::uint64_t coeff_real_1 = coeff_real_1_;
    const std::uint64_t coeff_real_2 = coeff_real_2_;
    const std::uint64_t coeff_real_3 = coeff_real_3_;
    const std::uint64_t coeff_real_4 = coeff_real_4_;
    const std::uint64_t coeff_real_5 = coeff_real_5_;
    const std::uint64_t coeff_real_6 = coeff_real_6_;
    const std::uint64_t coeff_imag_0 = coeff_imag_0_;
    const std::uint64_t coeff_imag_1 = coeff_imag_1_;
    const std::uint64_t coeff_imag_2 = coeff_imag_2_;
    const std::uint64_t coeff_imag_3 = coeff_imag_3_;
    const std::uint64_t coeff_imag_4 = coeff_imag_4_;
    const std::uint64_t coeff_imag_5 = coeff_imag_5_;
    const std::uint64_t coeff_imag_6 = coeff_imag_6_;
    std::uint64_t coeff_real_0_next = coeff_real_0;
    std::uint64_t coeff_real_1_next = coeff_real_1;
    std::uint64_t coeff_real_2_next = coeff_real_2;
    std::uint64_t coeff_real_3_next = coeff_real_3;
    std::uint64_t coeff_real_4_next = coeff_real_4;
    std::uint64_t coeff_real_5_next = coeff_real_5;
    std::uint64_t coeff_real_6_next = coeff_real_6;
    std::uint64_t coeff_imag_0_next = coeff_imag_0;
    std::uint64_t coeff_imag_1_next = coeff_imag_1;
    std::uint64_t coeff_imag_2_next = coeff_imag_2;
    std::uint64_t coeff_imag_3_next = coeff_imag_3;
    std::uint64_t coeff_imag_4_next = coeff_imag_4;
    std::uint64_t coeff_imag_5_next = coeff_imag_5;
    std::uint64_t coeff_imag_6_next = coeff_imag_6;
    const std::uint64_t dr[7] = {data_real_0, data_real_1, data_real_2, data_real_3,
                                 data_real_4, data_real_5, data_real_6};
    const std::uint64_t dim[7] = {data_imag_0, data_imag_1, data_imag_2, data_imag_3,
                                  data_imag_4, data_imag_5, data_imag_6};
    const std::uint64_t cr[7] = {coeff_real_0, coeff_real_1, coeff_real_2, coeff_real_3,
                                 coeff_real_4, coeff_real_5, coeff_real_6};
    const std::uint64_t ci[7] = {coeff_imag_0, coeff_imag_1, coeff_imag_2, coeff_imag_3,
                                 coeff_imag_4, coeff_imag_5, coeff_imag_6};
    std::uint64_t cr_next[7] = {0, 0, 0, 0, 0, 0, 0};
    std::uint64_t ci_next[7] = {0, 0, 0, 0, 0, 0, 0};
    const std::int64_t er = sign_extend(error_real, P::kDataWidth);
    const std::int64_t ei = sign_extend(error_imag, P::kDataWidth);

    if (rst_n == 0) {
      for (int i = 0; i < P::kTapNum; ++i) {
        cr_next[i] = (i == P::kCenterTap) ? 0x2000u : 0u;
        ci_next[i] = 0;
      }
    } else {
      for (int i = 0; i < P::kTapNum; ++i) {
        const std::int64_t re = sign_extend(dr[i], P::kDataWidth);
        const std::int64_t im = sign_extend(dim[i], P::kDataWidth);
        // Auxiliary accumulators are AUX_WIDTH bits: products and sums wrap there.
        const std::int64_t aux_re = wrap_signed(wrap_signed(er * re, P::kAuxWidth) +
                                                wrap_signed(ei * im, P::kAuxWidth), P::kAuxWidth);
        const std::int64_t aux_im = wrap_signed(wrap_signed(ei * re, P::kAuxWidth) -
                                                wrap_signed(er * im, P::kAuxWidth), P::kAuxWidth);
        const std::int64_t rnd_re = wrap_signed(aux_re << 4, P::kAuxWidth);
        const std::int64_t rnd_im = wrap_signed(aux_im << 4, P::kAuxWidth);
        // [DATA_WIDTH+COEFF_WIDTH -: DATA_WIDTH] selects bits
        // [DATA_WIDTH+COEFF_WIDTH : COEFF_WIDTH+1].  A part select is unsigned,
        // so the following `>>> MU` behaves as a logical shift.
        const std::uint64_t part_re =
            (static_cast<std::uint64_t>(rnd_re) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
        const std::uint64_t part_im =
            (static_cast<std::uint64_t>(rnd_im) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
        const std::uint64_t acc_re = part_re >> P::kMu;
        const std::uint64_t acc_im = part_im >> P::kMu;
        cr_next[i] = (cr[i] - acc_re) & mask_of(P::kCoeffWidth);
        ci_next[i] = (ci[i] - acc_im) & mask_of(P::kCoeffWidth);
      }
    }
    coeff_real_0_next = cr_next[0]; coeff_real_1_next = cr_next[1];
    coeff_real_2_next = cr_next[2]; coeff_real_3_next = cr_next[3];
    coeff_real_4_next = cr_next[4]; coeff_real_5_next = cr_next[5];
    coeff_real_6_next = cr_next[6];
    coeff_imag_0_next = ci_next[0]; coeff_imag_1_next = ci_next[1];
    coeff_imag_2_next = ci_next[2]; coeff_imag_3_next = ci_next[3];
    coeff_imag_4_next = ci_next[4]; coeff_imag_5_next = ci_next[5];
    coeff_imag_6_next = ci_next[6];
    coeff_real_0_ = coeff_real_0_next;
    coeff_real_1_ = coeff_real_1_next;
    coeff_real_2_ = coeff_real_2_next;
    coeff_real_3_ = coeff_real_3_next;
    coeff_real_4_ = coeff_real_4_next;
    coeff_real_5_ = coeff_real_5_next;
    coeff_real_6_ = coeff_real_6_next;
    coeff_imag_0_ = coeff_imag_0_next;
    coeff_imag_1_ = coeff_imag_1_next;
    coeff_imag_2_ = coeff_imag_2_next;
    coeff_imag_3_ = coeff_imag_3_next;
    coeff_imag_4_ = coeff_imag_4_next;
    coeff_imag_5_ = coeff_imag_5_next;
    coeff_imag_6_ = coeff_imag_6_next;
    this->coeff_real_0.write(coeff_real_0_next);
    this->coeff_real_1.write(coeff_real_1_next);
    this->coeff_real_2.write(coeff_real_2_next);
    this->coeff_real_3.write(coeff_real_3_next);
    this->coeff_real_4.write(coeff_real_4_next);
    this->coeff_real_5.write(coeff_real_5_next);
    this->coeff_real_6.write(coeff_real_6_next);
    this->coeff_imag_0.write(coeff_imag_0_next);
    this->coeff_imag_1.write(coeff_imag_1_next);
    this->coeff_imag_2.write(coeff_imag_2_next);
    this->coeff_imag_3.write(coeff_imag_3_next);
    this->coeff_imag_4.write(coeff_imag_4_next);
    this->coeff_imag_5.write(coeff_imag_5_next);
    this->coeff_imag_6.write(coeff_imag_6_next);
  }

  std::uint64_t coeff_real_0_ = 0;
  std::uint64_t coeff_real_1_ = 0;
  std::uint64_t coeff_real_2_ = 0;
  std::uint64_t coeff_real_3_ = 0x2000;
  std::uint64_t coeff_real_4_ = 0;
  std::uint64_t coeff_real_5_ = 0;
  std::uint64_t coeff_real_6_ = 0;
  std::uint64_t coeff_imag_0_ = 0;
  std::uint64_t coeff_imag_1_ = 0;
  std::uint64_t coeff_imag_2_ = 0;
  std::uint64_t coeff_imag_3_ = 0;
  std::uint64_t coeff_imag_4_ = 0;
  std::uint64_t coeff_imag_5_ = 0;
  std::uint64_t coeff_imag_6_ = 0;
};

}  // namespace coeff_update
}  // namespace cbb_sc
