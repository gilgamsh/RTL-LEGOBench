// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `adder_tree`.
//
// RTL: benchmark/library/rtl/adder_tree.sv
// Contract: contracts/poly_decimator_0001.json
//
// Pipelined adder tree.  LATENCY = GROWTH + 1 stages; `valid_in` travels
// down the same pipeline, so valid_out is the LATENCY-cycle-delayed handshake.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "adder_tree_params.h"

namespace cbb_sc {
namespace adder_tree {

struct Request {
  std::uint64_t arst_n = 0;
  std::uint64_t valid_in = 0;
  std::uint64_t data_in_0 = 0;
  std::uint64_t data_in_1 = 0;
  std::uint64_t data_in_2 = 0;
  std::uint64_t data_in_3 = 0;
  std::uint64_t data_in_4 = 0;
  std::uint64_t data_in_5 = 0;
  std::uint64_t data_in_6 = 0;
  std::uint64_t data_in_7 = 0;
};

struct Response {
  std::uint64_t sum_out = 0;
  std::uint64_t valid_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t sum_p0 = 0;
  std::uint64_t sum_p1 = 0;
  std::uint64_t sum_p2 = 0;
  std::uint64_t sum_p3 = 0;
  std::uint64_t valid_p0 = 0;
  std::uint64_t valid_p1 = 0;
  std::uint64_t valid_p2 = 0;
  std::uint64_t valid_p3 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "arst_n=" << rq.arst_n
     << "," "valid_in=" << rq.valid_in
     << "," "data_in_0=" << rq.data_in_0
     << "," "data_in_1=" << rq.data_in_1
     << "," "data_in_2=" << rq.data_in_2
     << "," "data_in_3=" << rq.data_in_3
     << "," "data_in_4=" << rq.data_in_4
     << "," "data_in_5=" << rq.data_in_5
     << "," "data_in_6=" << rq.data_in_6
     << "," "data_in_7=" << rq.data_in_7
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "sum_out=" << rsp.sum_out
     << "," "valid_out=" << rsp.valid_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct AdderTreeContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t arst_n = rq.arst_n;
    const std::uint64_t valid_in = rq.valid_in;
    const std::uint64_t data_in_0 = rq.data_in_0;
    const std::uint64_t data_in_1 = rq.data_in_1;
    const std::uint64_t data_in_2 = rq.data_in_2;
    const std::uint64_t data_in_3 = rq.data_in_3;
    const std::uint64_t data_in_4 = rq.data_in_4;
    const std::uint64_t data_in_5 = rq.data_in_5;
    const std::uint64_t data_in_6 = rq.data_in_6;
    const std::uint64_t data_in_7 = rq.data_in_7;
    const std::uint64_t sum_p0 = st.sum_p0;
    const std::uint64_t sum_p1 = st.sum_p1;
    const std::uint64_t sum_p2 = st.sum_p2;
    const std::uint64_t sum_p3 = st.sum_p3;
    const std::uint64_t valid_p0 = st.valid_p0;
    const std::uint64_t valid_p1 = st.valid_p1;
    const std::uint64_t valid_p2 = st.valid_p2;
    const std::uint64_t valid_p3 = st.valid_p3;
    std::uint64_t sum_p0_next = sum_p0;
    std::uint64_t sum_p1_next = sum_p1;
    std::uint64_t sum_p2_next = sum_p2;
    std::uint64_t sum_p3_next = sum_p3;
    std::uint64_t valid_p0_next = valid_p0;
    std::uint64_t valid_p1_next = valid_p1;
    std::uint64_t valid_p2_next = valid_p2;
    std::uint64_t valid_p3_next = valid_p3;
    std::uint64_t sum_out = 0;
    std::uint64_t valid_out = 0;
    const std::uint64_t din[8] = {data_in_0, data_in_1, data_in_2, data_in_3,
                                  data_in_4, data_in_5, data_in_6, data_in_7};
    if (arst_n == 0) {
      sum_p0_next = 0; sum_p1_next = 0; sum_p2_next = 0; sum_p3_next = 0;
      valid_p0_next = 0; valid_p1_next = 0; valid_p2_next = 0; valid_p3_next = 0;
    } else {
      // sum_comb accumulates in OUTPUT_WIDTH bits; each addend is the
      // GROWTH-bit sign extension of data_in[i][DATA_WIDTH-1].
      std::uint64_t sum_comb = 0;
      for (int i = 0; i < P::kNumInputs; ++i) {
        const std::uint64_t raw = din[i] & mask_of(P::kDataWidth);
        const std::uint64_t ext = ((raw >> (P::kDataWidth - 1)) & 1u)
                                      ? (raw | (mask_of(P::kGrowth) << P::kDataWidth))
                                      : raw;
        sum_comb = (sum_comb + ext) & mask_of(P::kOutputWidth);
      }
      sum_p0_next = sum_comb;
      valid_p0_next = (valid_in != 0) ? 1u : 0u;
      sum_p1_next = sum_p0; valid_p1_next = valid_p0;
      sum_p2_next = sum_p1; valid_p2_next = valid_p1;
      sum_p3_next = sum_p2; valid_p3_next = valid_p2;
    }
    // Outputs are the POST-edge registers, as in the RTL's continuous assign.
    sum_out = sum_p3_next;
    valid_out = valid_p3_next;
    st.sum_p0 = sum_p0_next;
    st.sum_p1 = sum_p1_next;
    st.sum_p2 = sum_p2_next;
    st.sum_p3 = sum_p3_next;
    st.valid_p0 = valid_p0_next;
    st.valid_p1 = valid_p1_next;
    st.valid_p2 = valid_p2_next;
    st.valid_p3 = valid_p3_next;
    Response rsp;
    rsp.sum_out = sum_out;
    rsp.valid_out = valid_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class AdderTreeArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(AdderTreeArch);
  explicit AdderTreeArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = AdderTreeContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace adder_tree
}  // namespace cbb_sc
