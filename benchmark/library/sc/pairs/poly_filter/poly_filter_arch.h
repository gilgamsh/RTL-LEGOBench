// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `poly_filter`.
//
// RTL: benchmark/library/rtl/poly_filter.sv
// Contract: contracts/poly_decimator_0001.json
//
// Polyphase decimator: sample/phase register, per-tap coeff_ram reads, an
// 8-input adder_tree (LATENCY 4) and an output register, so `valid` trails
// `valid_in` by six enabled edges.  The coeff_ram contents are the RTL's
// constant default table (coefficient i equals i + 1); coeff_ram itself has
// no reset, so the coefficient registers keep clocking during reset.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "poly_filter_params.h"

namespace cbb_sc {
namespace poly_filter {

struct Request {
  std::uint64_t arst_n = 0;
  std::uint64_t valid_in = 0;
  std::uint64_t phase = 0;
  std::uint64_t sample_buffer_0 = 0;
  std::uint64_t sample_buffer_1 = 0;
  std::uint64_t sample_buffer_2 = 0;
  std::uint64_t sample_buffer_3 = 0;
  std::uint64_t sample_buffer_4 = 0;
  std::uint64_t sample_buffer_5 = 0;
  std::uint64_t sample_buffer_6 = 0;
  std::uint64_t sample_buffer_7 = 0;
};

struct Response {
  std::uint64_t filter_out = 0;
  std::uint64_t valid = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t sample_reg_0 = 0;
  std::uint64_t sample_reg_1 = 0;
  std::uint64_t sample_reg_2 = 0;
  std::uint64_t sample_reg_3 = 0;
  std::uint64_t sample_reg_4 = 0;
  std::uint64_t sample_reg_5 = 0;
  std::uint64_t sample_reg_6 = 0;
  std::uint64_t sample_reg_7 = 0;
  std::uint64_t phase_reg = 0;
  std::uint64_t valid_stage0 = 0;
  std::uint64_t valid_stage1 = 0;
  std::uint64_t coeff_0 = 0;
  std::uint64_t coeff_1 = 0;
  std::uint64_t coeff_2 = 0;
  std::uint64_t coeff_3 = 0;
  std::uint64_t coeff_4 = 0;
  std::uint64_t coeff_5 = 0;
  std::uint64_t coeff_6 = 0;
  std::uint64_t coeff_7 = 0;
  std::uint64_t sum_p0 = 0;
  std::uint64_t sum_p1 = 0;
  std::uint64_t sum_p2 = 0;
  std::uint64_t sum_p3 = 0;
  std::uint64_t valid_p0 = 0;
  std::uint64_t valid_p1 = 0;
  std::uint64_t valid_p2 = 0;
  std::uint64_t valid_p3 = 0;
  std::uint64_t filter_out = 0;
  std::uint64_t valid = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "arst_n=" << rq.arst_n
     << "," "valid_in=" << rq.valid_in
     << "," "phase=" << rq.phase
     << "," "sample_buffer_0=" << rq.sample_buffer_0
     << "," "sample_buffer_1=" << rq.sample_buffer_1
     << "," "sample_buffer_2=" << rq.sample_buffer_2
     << "," "sample_buffer_3=" << rq.sample_buffer_3
     << "," "sample_buffer_4=" << rq.sample_buffer_4
     << "," "sample_buffer_5=" << rq.sample_buffer_5
     << "," "sample_buffer_6=" << rq.sample_buffer_6
     << "," "sample_buffer_7=" << rq.sample_buffer_7
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "filter_out=" << rsp.filter_out
     << "," "valid=" << rsp.valid
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct PolyFilterContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t arst_n = rq.arst_n;
    const std::uint64_t valid_in = rq.valid_in;
    const std::uint64_t phase = rq.phase;
    const std::uint64_t sample_buffer_0 = rq.sample_buffer_0;
    const std::uint64_t sample_buffer_1 = rq.sample_buffer_1;
    const std::uint64_t sample_buffer_2 = rq.sample_buffer_2;
    const std::uint64_t sample_buffer_3 = rq.sample_buffer_3;
    const std::uint64_t sample_buffer_4 = rq.sample_buffer_4;
    const std::uint64_t sample_buffer_5 = rq.sample_buffer_5;
    const std::uint64_t sample_buffer_6 = rq.sample_buffer_6;
    const std::uint64_t sample_buffer_7 = rq.sample_buffer_7;
    const std::uint64_t sample_reg_0 = st.sample_reg_0;
    const std::uint64_t sample_reg_1 = st.sample_reg_1;
    const std::uint64_t sample_reg_2 = st.sample_reg_2;
    const std::uint64_t sample_reg_3 = st.sample_reg_3;
    const std::uint64_t sample_reg_4 = st.sample_reg_4;
    const std::uint64_t sample_reg_5 = st.sample_reg_5;
    const std::uint64_t sample_reg_6 = st.sample_reg_6;
    const std::uint64_t sample_reg_7 = st.sample_reg_7;
    const std::uint64_t phase_reg = st.phase_reg;
    const std::uint64_t valid_stage0 = st.valid_stage0;
    const std::uint64_t valid_stage1 = st.valid_stage1;
    const std::uint64_t coeff_0 = st.coeff_0;
    const std::uint64_t coeff_1 = st.coeff_1;
    const std::uint64_t coeff_2 = st.coeff_2;
    const std::uint64_t coeff_3 = st.coeff_3;
    const std::uint64_t coeff_4 = st.coeff_4;
    const std::uint64_t coeff_5 = st.coeff_5;
    const std::uint64_t coeff_6 = st.coeff_6;
    const std::uint64_t coeff_7 = st.coeff_7;
    const std::uint64_t sum_p0 = st.sum_p0;
    const std::uint64_t sum_p1 = st.sum_p1;
    const std::uint64_t sum_p2 = st.sum_p2;
    const std::uint64_t sum_p3 = st.sum_p3;
    const std::uint64_t valid_p0 = st.valid_p0;
    const std::uint64_t valid_p1 = st.valid_p1;
    const std::uint64_t valid_p2 = st.valid_p2;
    const std::uint64_t valid_p3 = st.valid_p3;
    const std::uint64_t filter_out = st.filter_out;
    const std::uint64_t valid = st.valid;
    std::uint64_t sample_reg_0_next = sample_reg_0;
    std::uint64_t sample_reg_1_next = sample_reg_1;
    std::uint64_t sample_reg_2_next = sample_reg_2;
    std::uint64_t sample_reg_3_next = sample_reg_3;
    std::uint64_t sample_reg_4_next = sample_reg_4;
    std::uint64_t sample_reg_5_next = sample_reg_5;
    std::uint64_t sample_reg_6_next = sample_reg_6;
    std::uint64_t sample_reg_7_next = sample_reg_7;
    std::uint64_t phase_reg_next = phase_reg;
    std::uint64_t valid_stage0_next = valid_stage0;
    std::uint64_t valid_stage1_next = valid_stage1;
    std::uint64_t coeff_0_next = coeff_0;
    std::uint64_t coeff_1_next = coeff_1;
    std::uint64_t coeff_2_next = coeff_2;
    std::uint64_t coeff_3_next = coeff_3;
    std::uint64_t coeff_4_next = coeff_4;
    std::uint64_t coeff_5_next = coeff_5;
    std::uint64_t coeff_6_next = coeff_6;
    std::uint64_t coeff_7_next = coeff_7;
    std::uint64_t sum_p0_next = sum_p0;
    std::uint64_t sum_p1_next = sum_p1;
    std::uint64_t sum_p2_next = sum_p2;
    std::uint64_t sum_p3_next = sum_p3;
    std::uint64_t valid_p0_next = valid_p0;
    std::uint64_t valid_p1_next = valid_p1;
    std::uint64_t valid_p2_next = valid_p2;
    std::uint64_t valid_p3_next = valid_p3;
    std::uint64_t filter_out_next = filter_out;
    std::uint64_t valid_next = valid;
    const std::uint64_t sb[8] = {sample_buffer_0, sample_buffer_1, sample_buffer_2, sample_buffer_3,
                                 sample_buffer_4, sample_buffer_5, sample_buffer_6, sample_buffer_7};
    const std::uint64_t sreg[8] = {sample_reg_0, sample_reg_1, sample_reg_2, sample_reg_3,
                                   sample_reg_4, sample_reg_5, sample_reg_6, sample_reg_7};
    const std::uint64_t coef[8] = {coeff_0, coeff_1, coeff_2, coeff_3,
                                   coeff_4, coeff_5, coeff_6, coeff_7};
    const std::uint64_t sum_p[4] = {sum_p0, sum_p1, sum_p2, sum_p3};
    const std::uint64_t valid_p[4] = {valid_p0, valid_p1, valid_p2, valid_p3};
    std::uint64_t coef_nx[8];
    std::uint64_t sreg_nx[8];
    std::uint64_t sum_nx[4];
    std::uint64_t vld_nx[4];

    if (arst_n == 0) {
      for (int i = 0; i < 8; ++i) { sreg_nx[i] = 0; }
      phase_reg_next = 0;
      valid_stage0_next = 0;
      valid_stage1_next = 0;
      for (int i = 0; i < 4; ++i) { sum_nx[i] = 0; vld_nx[i] = 0; }
      filter_out_next = 0;
      valid_next = 0;
    } else {
      // Stage 0: register the sample vector and the phase.
      if (valid_in != 0) {
        for (int i = 0; i < 8; ++i) sreg_nx[i] = sb[i] & mask_of(P::kDataWidth);
        phase_reg_next = phase & mask_of(P::kPhaseWidth);
        valid_stage0_next = 1;
      } else {
        for (int i = 0; i < 8; ++i) sreg_nx[i] = sreg[i];
        phase_reg_next = phase_reg;
        valid_stage0_next = 0;
      }
      valid_stage1_next = valid_stage0;
      // Stage 1: eight coeff_ram instances, each a registered read of the
      // constant default table (coefficient i equals i + 1).
      for (int j = 0; j < 8; ++j) {
        const std::uint64_t addr = ((phase_reg * P::kTaps) + static_cast<std::uint64_t>(j)) &
                                   mask_of(P::kAddrWidth);
        coef_nx[j] = addr + 1;
      }
      // Stage 2: products of the PRE-edge samples and coefficients.
      std::uint64_t sum_comb = 0;
      for (int k = 0; k < 8; ++k) {
        const std::uint64_t product =
            (sreg[k] * coef[k]) & mask_of(P::kDataWidth + P::kCoeffWidth);
        // adder_tree sign-extends each DATA_WIDTH+COEFF_WIDTH addend by GROWTH bits.
        const std::uint64_t ext = ((product >> (P::kDataWidth + P::kCoeffWidth - 1)) & 1u)
                                      ? (product | (mask_of(P::kGrowth) << (P::kDataWidth + P::kCoeffWidth)))
                                      : product;
        sum_comb = (sum_comb + ext) & mask_of(P::kAccWidth);
      }
      sum_nx[0] = sum_comb;
      vld_nx[0] = valid_stage1;
      for (int i = 1; i < 4; ++i) { sum_nx[i] = sum_p[i - 1]; vld_nx[i] = valid_p[i - 1]; }
      // Stage 4: output registration.
      filter_out_next = sum_p[3];
      valid_next = valid_p[3];
    }

    sample_reg_0_next = sreg_nx[0]; sample_reg_1_next = sreg_nx[1];
    sample_reg_2_next = sreg_nx[2]; sample_reg_3_next = sreg_nx[3];
    sample_reg_4_next = sreg_nx[4]; sample_reg_5_next = sreg_nx[5];
    sample_reg_6_next = sreg_nx[6]; sample_reg_7_next = sreg_nx[7];
    coeff_0_next = coef_nx[0]; coeff_1_next = coef_nx[1];
    coeff_2_next = coef_nx[2]; coeff_3_next = coef_nx[3];
    coeff_4_next = coef_nx[4]; coeff_5_next = coef_nx[5];
    coeff_6_next = coef_nx[6]; coeff_7_next = coef_nx[7];
    sum_p0_next = sum_nx[0]; sum_p1_next = sum_nx[1];
    sum_p2_next = sum_nx[2]; sum_p3_next = sum_nx[3];
    valid_p0_next = vld_nx[0]; valid_p1_next = vld_nx[1];
    valid_p2_next = vld_nx[2]; valid_p3_next = vld_nx[3];
    st.sample_reg_0 = sample_reg_0_next;
    st.sample_reg_1 = sample_reg_1_next;
    st.sample_reg_2 = sample_reg_2_next;
    st.sample_reg_3 = sample_reg_3_next;
    st.sample_reg_4 = sample_reg_4_next;
    st.sample_reg_5 = sample_reg_5_next;
    st.sample_reg_6 = sample_reg_6_next;
    st.sample_reg_7 = sample_reg_7_next;
    st.phase_reg = phase_reg_next;
    st.valid_stage0 = valid_stage0_next;
    st.valid_stage1 = valid_stage1_next;
    st.coeff_0 = coeff_0_next;
    st.coeff_1 = coeff_1_next;
    st.coeff_2 = coeff_2_next;
    st.coeff_3 = coeff_3_next;
    st.coeff_4 = coeff_4_next;
    st.coeff_5 = coeff_5_next;
    st.coeff_6 = coeff_6_next;
    st.coeff_7 = coeff_7_next;
    st.sum_p0 = sum_p0_next;
    st.sum_p1 = sum_p1_next;
    st.sum_p2 = sum_p2_next;
    st.sum_p3 = sum_p3_next;
    st.valid_p0 = valid_p0_next;
    st.valid_p1 = valid_p1_next;
    st.valid_p2 = valid_p2_next;
    st.valid_p3 = valid_p3_next;
    st.filter_out = filter_out_next;
    st.valid = valid_next;
    Response rsp;
    rsp.filter_out = filter_out_next;
    rsp.valid = valid_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class PolyFilterArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(PolyFilterArch);
  explicit PolyFilterArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = PolyFilterContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace poly_filter
}  // namespace cbb_sc
