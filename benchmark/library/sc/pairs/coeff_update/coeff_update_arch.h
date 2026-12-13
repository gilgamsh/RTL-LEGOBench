// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `coeff_update`.
//
// RTL: benchmark/library/rtl/coeff_update.sv
// Contract: contracts/dynamic_equalizer_0008.json
//
// LMS/MCMA coefficient update.  The RTL's `>>> MU` applies to a part
// select, which is unsigned, so it is a logical shift; the four-state
// `!== 1'bx` guard around the update is always true in 2-state simulation
// and is therefore not modelled.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "coeff_update_params.h"

namespace cbb_sc {
namespace coeff_update {

struct Request {
  std::uint64_t rst_n = 0;
  std::uint64_t error_real = 0;
  std::uint64_t error_imag = 0;
  std::uint64_t data_real_0 = 0;
  std::uint64_t data_real_1 = 0;
  std::uint64_t data_real_2 = 0;
  std::uint64_t data_real_3 = 0;
  std::uint64_t data_real_4 = 0;
  std::uint64_t data_real_5 = 0;
  std::uint64_t data_real_6 = 0;
  std::uint64_t data_imag_0 = 0;
  std::uint64_t data_imag_1 = 0;
  std::uint64_t data_imag_2 = 0;
  std::uint64_t data_imag_3 = 0;
  std::uint64_t data_imag_4 = 0;
  std::uint64_t data_imag_5 = 0;
  std::uint64_t data_imag_6 = 0;
};

struct Response {
  std::uint64_t coeff_real_0 = 0;
  std::uint64_t coeff_real_1 = 0;
  std::uint64_t coeff_real_2 = 0;
  std::uint64_t coeff_real_3 = 0;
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

// Architectural state: the RTL's registers, no clock attached.
struct State {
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
     << "," "error_real=" << rq.error_real
     << "," "error_imag=" << rq.error_imag
     << "," "data_real_0=" << rq.data_real_0
     << "," "data_real_1=" << rq.data_real_1
     << "," "data_real_2=" << rq.data_real_2
     << "," "data_real_3=" << rq.data_real_3
     << "," "data_real_4=" << rq.data_real_4
     << "," "data_real_5=" << rq.data_real_5
     << "," "data_real_6=" << rq.data_real_6
     << "," "data_imag_0=" << rq.data_imag_0
     << "," "data_imag_1=" << rq.data_imag_1
     << "," "data_imag_2=" << rq.data_imag_2
     << "," "data_imag_3=" << rq.data_imag_3
     << "," "data_imag_4=" << rq.data_imag_4
     << "," "data_imag_5=" << rq.data_imag_5
     << "," "data_imag_6=" << rq.data_imag_6
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "coeff_real_0=" << rsp.coeff_real_0
     << "," "coeff_real_1=" << rsp.coeff_real_1
     << "," "coeff_real_2=" << rsp.coeff_real_2
     << "," "coeff_real_3=" << rsp.coeff_real_3
     << "," "coeff_real_4=" << rsp.coeff_real_4
     << "," "coeff_real_5=" << rsp.coeff_real_5
     << "," "coeff_real_6=" << rsp.coeff_real_6
     << "," "coeff_imag_0=" << rsp.coeff_imag_0
     << "," "coeff_imag_1=" << rsp.coeff_imag_1
     << "," "coeff_imag_2=" << rsp.coeff_imag_2
     << "," "coeff_imag_3=" << rsp.coeff_imag_3
     << "," "coeff_imag_4=" << rsp.coeff_imag_4
     << "," "coeff_imag_5=" << rsp.coeff_imag_5
     << "," "coeff_imag_6=" << rsp.coeff_imag_6
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct CoeffUpdateContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst_n = rq.rst_n;
    const std::uint64_t error_real = rq.error_real;
    const std::uint64_t error_imag = rq.error_imag;
    const std::uint64_t data_real_0 = rq.data_real_0;
    const std::uint64_t data_real_1 = rq.data_real_1;
    const std::uint64_t data_real_2 = rq.data_real_2;
    const std::uint64_t data_real_3 = rq.data_real_3;
    const std::uint64_t data_real_4 = rq.data_real_4;
    const std::uint64_t data_real_5 = rq.data_real_5;
    const std::uint64_t data_real_6 = rq.data_real_6;
    const std::uint64_t data_imag_0 = rq.data_imag_0;
    const std::uint64_t data_imag_1 = rq.data_imag_1;
    const std::uint64_t data_imag_2 = rq.data_imag_2;
    const std::uint64_t data_imag_3 = rq.data_imag_3;
    const std::uint64_t data_imag_4 = rq.data_imag_4;
    const std::uint64_t data_imag_5 = rq.data_imag_5;
    const std::uint64_t data_imag_6 = rq.data_imag_6;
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
    rsp.coeff_real_0 = coeff_real_0_next;
    rsp.coeff_real_1 = coeff_real_1_next;
    rsp.coeff_real_2 = coeff_real_2_next;
    rsp.coeff_real_3 = coeff_real_3_next;
    rsp.coeff_real_4 = coeff_real_4_next;
    rsp.coeff_real_5 = coeff_real_5_next;
    rsp.coeff_real_6 = coeff_real_6_next;
    rsp.coeff_imag_0 = coeff_imag_0_next;
    rsp.coeff_imag_1 = coeff_imag_1_next;
    rsp.coeff_imag_2 = coeff_imag_2_next;
    rsp.coeff_imag_3 = coeff_imag_3_next;
    rsp.coeff_imag_4 = coeff_imag_4_next;
    rsp.coeff_imag_5 = coeff_imag_5_next;
    rsp.coeff_imag_6 = coeff_imag_6_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class CoeffUpdateArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(CoeffUpdateArch);
  explicit CoeffUpdateArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = CoeffUpdateContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace coeff_update
}  // namespace cbb_sc
