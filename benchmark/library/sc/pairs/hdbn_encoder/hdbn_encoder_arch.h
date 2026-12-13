// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `hdbn_encoder`.
//
// RTL: benchmark/library/rtl/hdbn_encoder.sv
// Contract: contracts/hdbn_codec_0001.json
//
// AMI/HDB3 line encoder.  A mark shifts a pulse into a PIPE_DEPTH-deep
// output pipeline, so p_out/n_out lag the encoded symbol by PIPE_DEPTH
// enabled clocks.  `clk_enable_in` low freezes the whole datapath.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "hdbn_encoder_params.h"

namespace cbb_sc {
namespace hdbn_encoder {

struct Request {
  std::uint64_t reset_in = 0;
  std::uint64_t clk_enable_in = 0;
  std::uint64_t data_in = 0;
  std::uint64_t output_gate_in = 0;
};

struct Response {
  std::uint64_t p_out = 0;
  std::uint64_t n_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t zero_count = 0;
  std::uint64_t last_polarity = 0;
  std::uint64_t pulse_parity = 0;
  std::uint64_t p_pipe_0 = 0;
  std::uint64_t p_pipe_1 = 0;
  std::uint64_t p_pipe_2 = 0;
  std::uint64_t p_pipe_3 = 0;
  std::uint64_t p_pipe_4 = 0;
  std::uint64_t p_pipe_5 = 0;
  std::uint64_t n_pipe_0 = 0;
  std::uint64_t n_pipe_1 = 0;
  std::uint64_t n_pipe_2 = 0;
  std::uint64_t n_pipe_3 = 0;
  std::uint64_t n_pipe_4 = 0;
  std::uint64_t n_pipe_5 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset_in=" << rq.reset_in
     << "," "clk_enable_in=" << rq.clk_enable_in
     << "," "data_in=" << rq.data_in
     << "," "output_gate_in=" << rq.output_gate_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "p_out=" << rsp.p_out
     << "," "n_out=" << rsp.n_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct HdbnEncoderContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset_in = rq.reset_in;
    const std::uint64_t clk_enable_in = rq.clk_enable_in;
    const std::uint64_t data_in = rq.data_in;
    const std::uint64_t output_gate_in = rq.output_gate_in;
    const std::uint64_t zero_count = st.zero_count;
    const std::uint64_t last_polarity = st.last_polarity;
    const std::uint64_t pulse_parity = st.pulse_parity;
    const std::uint64_t p_pipe_0 = st.p_pipe_0;
    const std::uint64_t p_pipe_1 = st.p_pipe_1;
    const std::uint64_t p_pipe_2 = st.p_pipe_2;
    const std::uint64_t p_pipe_3 = st.p_pipe_3;
    const std::uint64_t p_pipe_4 = st.p_pipe_4;
    const std::uint64_t p_pipe_5 = st.p_pipe_5;
    const std::uint64_t n_pipe_0 = st.n_pipe_0;
    const std::uint64_t n_pipe_1 = st.n_pipe_1;
    const std::uint64_t n_pipe_2 = st.n_pipe_2;
    const std::uint64_t n_pipe_3 = st.n_pipe_3;
    const std::uint64_t n_pipe_4 = st.n_pipe_4;
    const std::uint64_t n_pipe_5 = st.n_pipe_5;
    std::uint64_t zero_count_next = zero_count;
    std::uint64_t last_polarity_next = last_polarity;
    std::uint64_t pulse_parity_next = pulse_parity;
    std::uint64_t p_pipe_0_next = p_pipe_0;
    std::uint64_t p_pipe_1_next = p_pipe_1;
    std::uint64_t p_pipe_2_next = p_pipe_2;
    std::uint64_t p_pipe_3_next = p_pipe_3;
    std::uint64_t p_pipe_4_next = p_pipe_4;
    std::uint64_t p_pipe_5_next = p_pipe_5;
    std::uint64_t n_pipe_0_next = n_pipe_0;
    std::uint64_t n_pipe_1_next = n_pipe_1;
    std::uint64_t n_pipe_2_next = n_pipe_2;
    std::uint64_t n_pipe_3_next = n_pipe_3;
    std::uint64_t n_pipe_4_next = n_pipe_4;
    std::uint64_t n_pipe_5_next = n_pipe_5;
    std::uint64_t p_out = 0;
    std::uint64_t n_out = 0;
    const std::uint64_t p_cur[6] = {p_pipe_0, p_pipe_1, p_pipe_2, p_pipe_3, p_pipe_4, p_pipe_5};
    const std::uint64_t n_cur[6] = {n_pipe_0, n_pipe_1, n_pipe_2, n_pipe_3, n_pipe_4, n_pipe_5};
    std::uint64_t p_nx[6];
    std::uint64_t n_nx[6];
    for (int i = 0; i < 6; ++i) { p_nx[i] = p_cur[i]; n_nx[i] = n_cur[i]; }
    const std::uint64_t zc = zero_count & mask_of(P::kZeroCountWidth);

    if (reset_in != 0) {
      zero_count_next = 0;
      last_polarity_next = 0;
      pulse_parity_next = 0;
      for (int i = 0; i < 6; ++i) { p_nx[i] = 0; n_nx[i] = 0; }
    } else if (clk_enable_in != 0) {
      for (int i = 5; i > 0; --i) { p_nx[i] = p_cur[i - 1]; n_nx[i] = n_cur[i - 1]; }
      p_nx[0] = 0;
      n_nx[0] = 0;
      if (data_in != 0) {
        // AMI mark: alternate polarity (positive is logic 1).
        p_nx[0] = (~last_polarity) & 1u;
        n_nx[0] = last_polarity & 1u;
        last_polarity_next = (~last_polarity) & 1u;
        pulse_parity_next = (~pulse_parity) & 1u;
        zero_count_next = 0;
      } else if (zc == static_cast<std::uint64_t>(P::kEncoderType)) {
        if ((P::kEncoderType == 3) && (pulse_parity != 0)) {
          p_nx[0] = last_polarity & 1u;
          n_nx[0] = (~last_polarity) & 1u;
        } else {
          p_nx[P::kEncoderType] = (~last_polarity) & 1u;
          n_nx[P::kEncoderType] = last_polarity & 1u;
          p_nx[0] = (~last_polarity) & 1u;
          n_nx[0] = last_polarity & 1u;
          last_polarity_next = (~last_polarity) & 1u;
        }
        pulse_parity_next = 0;
        zero_count_next = 0;
      } else {
        zero_count_next = (zc + 1) & mask_of(P::kZeroCountWidth);
      }
    }
    p_pipe_0_next = p_nx[0]; p_pipe_1_next = p_nx[1]; p_pipe_2_next = p_nx[2];
    p_pipe_3_next = p_nx[3]; p_pipe_4_next = p_nx[4]; p_pipe_5_next = p_nx[5];
    n_pipe_0_next = n_nx[0]; n_pipe_1_next = n_nx[1]; n_pipe_2_next = n_nx[2];
    n_pipe_3_next = n_nx[3]; n_pipe_4_next = n_nx[4]; n_pipe_5_next = n_nx[5];
    // p_out/n_out are continuous assigns of the post-edge pipe registers.
    p_out = (output_gate_in != 0)
                ? ((p_nx[5] & 1u) ? static_cast<std::uint64_t>(P::kPulseActiveState)
                                  : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u))
                : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u);
    n_out = (output_gate_in != 0)
                ? ((n_nx[5] & 1u) ? static_cast<std::uint64_t>(P::kPulseActiveState)
                                  : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u))
                : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u);
    st.zero_count = zero_count_next;
    st.last_polarity = last_polarity_next;
    st.pulse_parity = pulse_parity_next;
    st.p_pipe_0 = p_pipe_0_next;
    st.p_pipe_1 = p_pipe_1_next;
    st.p_pipe_2 = p_pipe_2_next;
    st.p_pipe_3 = p_pipe_3_next;
    st.p_pipe_4 = p_pipe_4_next;
    st.p_pipe_5 = p_pipe_5_next;
    st.n_pipe_0 = n_pipe_0_next;
    st.n_pipe_1 = n_pipe_1_next;
    st.n_pipe_2 = n_pipe_2_next;
    st.n_pipe_3 = n_pipe_3_next;
    st.n_pipe_4 = n_pipe_4_next;
    st.n_pipe_5 = n_pipe_5_next;
    Response rsp;
    rsp.p_out = p_out;
    rsp.n_out = n_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class HdbnEncoderArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(HdbnEncoderArch);
  explicit HdbnEncoderArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = HdbnEncoderContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace hdbn_encoder
}  // namespace cbb_sc
