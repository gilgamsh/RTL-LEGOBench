// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `dynamic_equalizer`.
//
// RTL: benchmark/library/rtl/dynamic_equalizer.sv
// Contract: contracts/dynamic_equalizer_0008.json
//
// Complex adaptive equalizer: a TAP_NUM-deep complex delay line, a complex
// FIR, error_calc and coeff_update, flattened into one state.  The FIR
// accumulator is DATA_WIDTH+COEFF_WIDTH+1 bits, so products and partial
// sums wrap there; the output taps bits [32:17] of the rounded accumulator.
// error_calc's `desired_*` ports are unused by the RTL.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "dynamic_equalizer_params.h"

namespace cbb_sc {
namespace dynamic_equalizer {

struct Request {
  std::uint64_t rst_n = 0;
  std::uint64_t data_in_real = 0;
  std::uint64_t data_in_imag = 0;
};

struct Response {
  std::uint64_t data_out_real = 0;
  std::uint64_t data_out_imag = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t shift_real_0 = 0;
  std::uint64_t shift_real_1 = 0;
  std::uint64_t shift_real_2 = 0;
  std::uint64_t shift_real_3 = 0;
  std::uint64_t shift_real_4 = 0;
  std::uint64_t shift_real_5 = 0;
  std::uint64_t shift_real_6 = 0;
  std::uint64_t shift_imag_0 = 0;
  std::uint64_t shift_imag_1 = 0;
  std::uint64_t shift_imag_2 = 0;
  std::uint64_t shift_imag_3 = 0;
  std::uint64_t shift_imag_4 = 0;
  std::uint64_t shift_imag_5 = 0;
  std::uint64_t shift_imag_6 = 0;
  std::uint64_t coeff_real_0 = 0;
  std::uint64_t coeff_real_1 = 0;
  std::uint64_t coeff_real_2 = 0;
  std::uint64_t coeff_real_3 = 0x2000;
  std::uint64_t coeff_real_4 = 0;
  std::uint64_t coeff_real_5 = 0;
  std::uint64_t coeff_real_6 = 0;
  std::uint64_t coeff_imag_0 = 0;
  std::uint64_t coeff_imag_1 = 0;
  std::uint64_t coeff_imag_2 = 0;
  std::uint64_t coeff_imag_3 = 0;
  std::uint64_t coeff_imag_4 = 0;
  std::uint64_t coeff_imag_5 = 0;
  std::uint64_t coeff_imag_6 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "rst_n=" << rq.rst_n
     << "," "data_in_real=" << rq.data_in_real
     << "," "data_in_imag=" << rq.data_in_imag
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "data_out_real=" << rsp.data_out_real
     << "," "data_out_imag=" << rsp.data_out_imag
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct DynamicEqualizerContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst_n = rq.rst_n;
    const std::uint64_t data_in_real = rq.data_in_real;
    const std::uint64_t data_in_imag = rq.data_in_imag;
    const std::uint64_t shift_real_0 = st.shift_real_0;
    const std::uint64_t shift_real_1 = st.shift_real_1;
    const std::uint64_t shift_real_2 = st.shift_real_2;
    const std::uint64_t shift_real_3 = st.shift_real_3;
    const std::uint64_t shift_real_4 = st.shift_real_4;
    const std::uint64_t shift_real_5 = st.shift_real_5;
    const std::uint64_t shift_real_6 = st.shift_real_6;
    const std::uint64_t shift_imag_0 = st.shift_imag_0;
    const std::uint64_t shift_imag_1 = st.shift_imag_1;
    const std::uint64_t shift_imag_2 = st.shift_imag_2;
    const std::uint64_t shift_imag_3 = st.shift_imag_3;
    const std::uint64_t shift_imag_4 = st.shift_imag_4;
    const std::uint64_t shift_imag_5 = st.shift_imag_5;
    const std::uint64_t shift_imag_6 = st.shift_imag_6;
    const std::uint64_t coeff_real_0 = st.coeff_real_0;
    const std::uint64_t coeff_real_1 = st.coeff_real_1;
    const std::uint64_t coeff_real_2 = st.coeff_real_2;
    const std::uint64_t coeff_real_3 = st.coeff_real_3;
    const std::uint64_t coeff_real_4 = st.coeff_real_4;
    const std::uint64_t coeff_real_5 = st.coeff_real_5;
    const std::uint64_t coeff_real_6 = st.coeff_real_6;
    const std::uint64_t coeff_imag_0 = st.coeff_imag_0;
    const std::uint64_t coeff_imag_1 = st.coeff_imag_1;
    const std::uint64_t coeff_imag_2 = st.coeff_imag_2;
    const std::uint64_t coeff_imag_3 = st.coeff_imag_3;
    const std::uint64_t coeff_imag_4 = st.coeff_imag_4;
    const std::uint64_t coeff_imag_5 = st.coeff_imag_5;
    const std::uint64_t coeff_imag_6 = st.coeff_imag_6;
    std::uint64_t shift_real_0_next = shift_real_0;
    std::uint64_t shift_real_1_next = shift_real_1;
    std::uint64_t shift_real_2_next = shift_real_2;
    std::uint64_t shift_real_3_next = shift_real_3;
    std::uint64_t shift_real_4_next = shift_real_4;
    std::uint64_t shift_real_5_next = shift_real_5;
    std::uint64_t shift_real_6_next = shift_real_6;
    std::uint64_t shift_imag_0_next = shift_imag_0;
    std::uint64_t shift_imag_1_next = shift_imag_1;
    std::uint64_t shift_imag_2_next = shift_imag_2;
    std::uint64_t shift_imag_3_next = shift_imag_3;
    std::uint64_t shift_imag_4_next = shift_imag_4;
    std::uint64_t shift_imag_5_next = shift_imag_5;
    std::uint64_t shift_imag_6_next = shift_imag_6;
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
    std::uint64_t data_out_real = 0;
    std::uint64_t data_out_imag = 0;
    auto fir = [&](const std::uint64_t* sr_, const std::uint64_t* si_,
                   const std::uint64_t* cr_, const std::uint64_t* ci_,
                   std::uint64_t& out_re, std::uint64_t& out_im) {
      // acc_real/acc_imag are DATA_WIDTH+COEFF_WIDTH+1 bits wide, so every
      // product, difference and accumulation is truncated to that width.
      std::int64_t acc_re = 0;
      std::int64_t acc_im = 0;
      for (int i = 0; i < 7; ++i) {
        const std::int64_t r = sign_extend(sr_[i], P::kDataWidth);
        const std::int64_t q = sign_extend(si_[i], P::kDataWidth);
        const std::int64_t crv = sign_extend(cr_[i], P::kCoeffWidth);
        const std::int64_t civ = sign_extend(ci_[i], P::kCoeffWidth);
        const std::int64_t term_re = wrap_signed(wrap_signed(r * crv, P::kAccWidth) -
                                                 wrap_signed(q * civ, P::kAccWidth), P::kAccWidth);
        const std::int64_t term_im = wrap_signed(wrap_signed(r * civ, P::kAccWidth) +
                                                 wrap_signed(q * crv, P::kAccWidth), P::kAccWidth);
        acc_re = wrap_signed(acc_re + term_re, P::kAccWidth);
        acc_im = wrap_signed(acc_im + term_im, P::kAccWidth);
      }
      // [DATA_WIDTH+COEFF_WIDTH -: DATA_WIDTH] selects bits
      // [DATA_WIDTH+COEFF_WIDTH : COEFF_WIDTH+1].
      const std::int64_t rnd_re = wrap_signed(acc_re << 4, P::kAccWidth);
      const std::int64_t rnd_im = wrap_signed(acc_im << 4, P::kAccWidth);
      out_re = (static_cast<std::uint64_t>(rnd_re) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
      out_im = (static_cast<std::uint64_t>(rnd_im) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
    };

    auto error_calc = [&](std::uint64_t dv, std::uint64_t& err_out) {
      // Mirrors error_calc.sv: `desired_*` inputs are unused.
      const std::int64_t d = sign_extend(dv, P::kDataWidth);
      const std::int64_t sq = wrap_signed(d * d, 2 * P::kDataWidth);
      const std::int64_t rad = wrap_signed(sq - 0x04000000LL, 2 * P::kDataWidth + 1);
      const std::int64_t full = wrap_signed(rad * d, P::kErrorWidth);
      const std::int64_t shifted = wrap_signed(full << 6, P::kErrorWidth);
      err_out = (static_cast<std::uint64_t>(shifted) >> (P::kErrorWidth - P::kDataWidth)) &
                mask_of(P::kDataWidth);
    };

    const std::uint64_t sr[7] = {shift_real_0, shift_real_1, shift_real_2, shift_real_3,
                                 shift_real_4, shift_real_5, shift_real_6};
    const std::uint64_t si[7] = {shift_imag_0, shift_imag_1, shift_imag_2, shift_imag_3,
                                 shift_imag_4, shift_imag_5, shift_imag_6};
    const std::uint64_t cr[7] = {coeff_real_0, coeff_real_1, coeff_real_2, coeff_real_3,
                                 coeff_real_4, coeff_real_5, coeff_real_6};
    const std::uint64_t ci[7] = {coeff_imag_0, coeff_imag_1, coeff_imag_2, coeff_imag_3,
                                 coeff_imag_4, coeff_imag_5, coeff_imag_6};

    // Pre-edge FIR output feeds error_calc, which feeds the coefficient update.
    std::uint64_t pre_re = 0;
    std::uint64_t pre_im = 0;
    fir(sr, si, cr, ci, pre_re, pre_im);
    std::uint64_t err_re_v = 0;
    std::uint64_t err_im_v = 0;
    error_calc(pre_re, err_re_v);
    error_calc(pre_im, err_im_v);

    std::uint64_t cr_nx[7];
    std::uint64_t ci_nx[7];
    std::uint64_t sr_nx[7];
    std::uint64_t si_nx[7];
    if (rst_n == 0) {
      for (int i = 0; i < 7; ++i) {
        sr_nx[i] = 0;
        si_nx[i] = 0;
        cr_nx[i] = (i == P::kCenterTap) ? 0x2000u : 0u;
        ci_nx[i] = 0;
      }
    } else {
      sr_nx[0] = data_in_real & mask_of(P::kDataWidth);
      si_nx[0] = data_in_imag & mask_of(P::kDataWidth);
      for (int i = 1; i < 7; ++i) {
        sr_nx[i] = sr[i - 1];
        si_nx[i] = si[i - 1];
      }
      const std::int64_t er = sign_extend(err_re_v, P::kDataWidth);
      const std::int64_t ei = sign_extend(err_im_v, P::kDataWidth);
      for (int i = 0; i < 7; ++i) {
        const std::int64_t dr = sign_extend(sr[i], P::kDataWidth);
        const std::int64_t di = sign_extend(si[i], P::kDataWidth);
        const std::int64_t aux_re = wrap_signed(wrap_signed(er * dr, P::kAuxWidth) +
                                                wrap_signed(ei * di, P::kAuxWidth), P::kAuxWidth);
        const std::int64_t aux_im = wrap_signed(wrap_signed(ei * dr, P::kAuxWidth) -
                                                wrap_signed(er * di, P::kAuxWidth), P::kAuxWidth);
        const std::int64_t rnd_re = wrap_signed(aux_re << 4, P::kAuxWidth);
        const std::int64_t rnd_im = wrap_signed(aux_im << 4, P::kAuxWidth);
        const std::uint64_t part_re =
            (static_cast<std::uint64_t>(rnd_re) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
        const std::uint64_t part_im =
            (static_cast<std::uint64_t>(rnd_im) >> (P::kCoeffWidth + 1)) & mask_of(P::kDataWidth);
        cr_nx[i] = (cr[i] - (part_re >> P::kMu)) & mask_of(P::kCoeffWidth);
        ci_nx[i] = (ci[i] - (part_im >> P::kMu)) & mask_of(P::kCoeffWidth);
      }
    }

    shift_real_0_next = sr_nx[0]; shift_real_1_next = sr_nx[1]; shift_real_2_next = sr_nx[2];
    shift_real_3_next = sr_nx[3]; shift_real_4_next = sr_nx[4]; shift_real_5_next = sr_nx[5];
    shift_real_6_next = sr_nx[6];
    shift_imag_0_next = si_nx[0]; shift_imag_1_next = si_nx[1]; shift_imag_2_next = si_nx[2];
    shift_imag_3_next = si_nx[3]; shift_imag_4_next = si_nx[4]; shift_imag_5_next = si_nx[5];
    shift_imag_6_next = si_nx[6];
    coeff_real_0_next = cr_nx[0]; coeff_real_1_next = cr_nx[1]; coeff_real_2_next = cr_nx[2];
    coeff_real_3_next = cr_nx[3]; coeff_real_4_next = cr_nx[4]; coeff_real_5_next = cr_nx[5];
    coeff_real_6_next = cr_nx[6];
    coeff_imag_0_next = ci_nx[0]; coeff_imag_1_next = ci_nx[1]; coeff_imag_2_next = ci_nx[2];
    coeff_imag_3_next = ci_nx[3]; coeff_imag_4_next = ci_nx[4]; coeff_imag_5_next = ci_nx[5];
    coeff_imag_6_next = ci_nx[6];

    // Outputs are continuous assigns of the POST-edge registers.
    fir(sr_nx, si_nx, cr_nx, ci_nx, data_out_real, data_out_imag);
    st.shift_real_0 = shift_real_0_next;
    st.shift_real_1 = shift_real_1_next;
    st.shift_real_2 = shift_real_2_next;
    st.shift_real_3 = shift_real_3_next;
    st.shift_real_4 = shift_real_4_next;
    st.shift_real_5 = shift_real_5_next;
    st.shift_real_6 = shift_real_6_next;
    st.shift_imag_0 = shift_imag_0_next;
    st.shift_imag_1 = shift_imag_1_next;
    st.shift_imag_2 = shift_imag_2_next;
    st.shift_imag_3 = shift_imag_3_next;
    st.shift_imag_4 = shift_imag_4_next;
    st.shift_imag_5 = shift_imag_5_next;
    st.shift_imag_6 = shift_imag_6_next;
    st.coeff_real_0 = coeff_real_0_next;
    st.coeff_real_1 = coeff_real_1_next;
    st.coeff_real_2 = coeff_real_2_next;
    st.coeff_real_3 = coeff_real_3_next;
    st.coeff_real_4 = coeff_real_4_next;
    st.coeff_real_5 = coeff_real_5_next;
    st.coeff_real_6 = coeff_real_6_next;
    st.coeff_imag_0 = coeff_imag_0_next;
    st.coeff_imag_1 = coeff_imag_1_next;
    st.coeff_imag_2 = coeff_imag_2_next;
    st.coeff_imag_3 = coeff_imag_3_next;
    st.coeff_imag_4 = coeff_imag_4_next;
    st.coeff_imag_5 = coeff_imag_5_next;
    st.coeff_imag_6 = coeff_imag_6_next;
    Response rsp;
    rsp.data_out_real = data_out_real;
    rsp.data_out_imag = data_out_imag;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DynamicEqualizerArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(DynamicEqualizerArch);
  explicit DynamicEqualizerArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = DynamicEqualizerContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace dynamic_equalizer
}  // namespace cbb_sc
