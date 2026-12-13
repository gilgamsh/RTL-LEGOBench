// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `hdbn_decoder`.
//
// RTL: benchmark/library/rtl/hdbn_decoder.sv
// Contract: contracts/hdbn_codec_0001.json
//
// AMI/HDB3 decoder.  data_out lags the decoded symbol by PIPE_DEPTH
// enabled clocks; code_error_out flags polarity/boundary violations.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "hdbn_decoder_params.h"

namespace cbb_sc {
namespace hdbn_decoder {

struct Request {
  std::uint64_t reset_in = 0;
  std::uint64_t clk_enable_in = 0;
  std::uint64_t p_in = 0;
  std::uint64_t n_in = 0;
};

struct Response {
  std::uint64_t data_out = 0;
  std::uint64_t code_error_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t zero_count = 0;
  std::uint64_t last_polarity = 0;
  std::uint64_t have_pulse = 0;
  std::uint64_t code_error_out = 0;
  std::uint64_t data_pipe_0 = 0;
  std::uint64_t data_pipe_1 = 0;
  std::uint64_t data_pipe_2 = 0;
  std::uint64_t data_pipe_3 = 0;
  std::uint64_t data_pipe_4 = 0;
  std::uint64_t data_pipe_5 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset_in=" << rq.reset_in
     << "," "clk_enable_in=" << rq.clk_enable_in
     << "," "p_in=" << rq.p_in
     << "," "n_in=" << rq.n_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "data_out=" << rsp.data_out
     << "," "code_error_out=" << rsp.code_error_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct HdbnDecoderContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset_in = rq.reset_in;
    const std::uint64_t clk_enable_in = rq.clk_enable_in;
    const std::uint64_t p_in = rq.p_in;
    const std::uint64_t n_in = rq.n_in;
    const std::uint64_t zero_count = st.zero_count;
    const std::uint64_t last_polarity = st.last_polarity;
    const std::uint64_t have_pulse = st.have_pulse;
    const std::uint64_t code_error_out = st.code_error_out;
    const std::uint64_t data_pipe_0 = st.data_pipe_0;
    const std::uint64_t data_pipe_1 = st.data_pipe_1;
    const std::uint64_t data_pipe_2 = st.data_pipe_2;
    const std::uint64_t data_pipe_3 = st.data_pipe_3;
    const std::uint64_t data_pipe_4 = st.data_pipe_4;
    const std::uint64_t data_pipe_5 = st.data_pipe_5;
    std::uint64_t zero_count_next = zero_count;
    std::uint64_t last_polarity_next = last_polarity;
    std::uint64_t have_pulse_next = have_pulse;
    std::uint64_t code_error_out_next = code_error_out;
    std::uint64_t data_pipe_0_next = data_pipe_0;
    std::uint64_t data_pipe_1_next = data_pipe_1;
    std::uint64_t data_pipe_2_next = data_pipe_2;
    std::uint64_t data_pipe_3_next = data_pipe_3;
    std::uint64_t data_pipe_4_next = data_pipe_4;
    std::uint64_t data_pipe_5_next = data_pipe_5;
    std::uint64_t data_out = 0;
    const std::uint64_t dp[6] = {data_pipe_0, data_pipe_1, data_pipe_2,
                                 data_pipe_3, data_pipe_4, data_pipe_5};
    std::uint64_t dp_nx[6];
    for (int i = 0; i < 6; ++i) dp_nx[i] = dp[i];
    const std::uint64_t zc = zero_count & mask_of(P::kZeroCountWidth);
    const std::uint64_t p_active = (p_in == static_cast<std::uint64_t>(P::kPulseActiveState)) ? 1u : 0u;
    const std::uint64_t n_active = (n_in == static_cast<std::uint64_t>(P::kPulseActiveState)) ? 1u : 0u;
    const std::uint64_t pulse_present = p_active ^ n_active;
    const std::uint64_t pulse_polarity = p_active;

    if (reset_in != 0) {
      zero_count_next = 0;
      last_polarity_next = 0;
      have_pulse_next = 0;
      code_error_out_next = 0;
      for (int i = 0; i < 6; ++i) dp_nx[i] = 0;
    } else if (clk_enable_in != 0) {
      for (int i = 5; i > 0; --i) dp_nx[i] = dp[i - 1];
      dp_nx[0] = 0;
      code_error_out_next = 0;
      if ((p_active != 0) && (n_active != 0)) {
        code_error_out_next = 1;
        zero_count_next = 0;
      } else if (pulse_present != 0) {
        if (have_pulse == 0) {
          dp_nx[0] = 1;
        } else if (pulse_polarity == last_polarity) {
          // A repeated polarity is a legal V only at the HDBn boundary.
          if (zc == static_cast<std::uint64_t>(P::kEncoderType)) {
            dp_nx[0] = 0;
          } else if (zc == static_cast<std::uint64_t>(P::kEncoderType - 1)) {
            dp_nx[P::kEncoderType] = 0;  // remove the balance pulse
            dp_nx[0] = 0;
          } else {
            code_error_out_next = 1;
            dp_nx[0] = 0;
          }
        } else {
          dp_nx[0] = 1;
        }
        last_polarity_next = pulse_polarity;
        have_pulse_next = 1;
        zero_count_next = 0;
      } else if ((have_pulse != 0) &&
                 (zc == static_cast<std::uint64_t>(P::kEncoderType))) {
        code_error_out_next = 1;
      } else if (zc < static_cast<std::uint64_t>(P::kEncoderType + 1)) {
        zero_count_next = (zc + 1) & mask_of(P::kZeroCountWidth);
      }
    }
    data_pipe_0_next = dp_nx[0]; data_pipe_1_next = dp_nx[1]; data_pipe_2_next = dp_nx[2];
    data_pipe_3_next = dp_nx[3]; data_pipe_4_next = dp_nx[4]; data_pipe_5_next = dp_nx[5];
    // data_out is a continuous assign of the post-edge pipe register.
    data_out = dp_nx[5];
    st.zero_count = zero_count_next;
    st.last_polarity = last_polarity_next;
    st.have_pulse = have_pulse_next;
    st.code_error_out = code_error_out_next;
    st.data_pipe_0 = data_pipe_0_next;
    st.data_pipe_1 = data_pipe_1_next;
    st.data_pipe_2 = data_pipe_2_next;
    st.data_pipe_3 = data_pipe_3_next;
    st.data_pipe_4 = data_pipe_4_next;
    st.data_pipe_5 = data_pipe_5_next;
    Response rsp;
    rsp.data_out = data_out;
    rsp.code_error_out = code_error_out_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class HdbnDecoderArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(HdbnDecoderArch);
  explicit HdbnDecoderArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = HdbnDecoderContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace hdbn_decoder
}  // namespace cbb_sc
