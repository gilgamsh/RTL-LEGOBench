// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `weight_stationary_pe`.
//
// RTL: benchmark/library/rtl/weight_stationary_pe.sv
// Contract: contracts/systolic_array_0001.json
//
// Weight-stationary MAC.  The RTL is unsigned throughout, so both the
// input_in*weight_reg product and the accumulation wrap modulo 2**DATA_WIDTH.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "weight_stationary_pe_params.h"

namespace cbb_sc {
namespace weight_stationary_pe {

struct Request {
  std::uint64_t reset = 0;
  std::uint64_t load_weight = 0;
  std::uint64_t valid = 0;
  std::uint64_t input_in = 0;
  std::uint64_t weight = 0;
  std::uint64_t psum_in = 0;
};

struct Response {
  std::uint64_t input_out = 0;
  std::uint64_t psum_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t weight_reg = 0;
  std::uint64_t input_out_reg = 0;
  std::uint64_t psum_out_reg = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset=" << rq.reset
     << "," "load_weight=" << rq.load_weight
     << "," "valid=" << rq.valid
     << "," "input_in=" << rq.input_in
     << "," "weight=" << rq.weight
     << "," "psum_in=" << rq.psum_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "input_out=" << rsp.input_out
     << "," "psum_out=" << rsp.psum_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct WeightStationaryPeContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset = rq.reset;
    const std::uint64_t load_weight = rq.load_weight;
    const std::uint64_t valid = rq.valid;
    const std::uint64_t input_in = rq.input_in;
    const std::uint64_t weight = rq.weight;
    const std::uint64_t psum_in = rq.psum_in;
    const std::uint64_t weight_reg = st.weight_reg;
    const std::uint64_t input_out_reg = st.input_out_reg;
    const std::uint64_t psum_out_reg = st.psum_out_reg;
    std::uint64_t weight_reg_next = weight_reg;
    std::uint64_t input_out_reg_next = input_out_reg;
    std::uint64_t psum_out_reg_next = psum_out_reg;
    std::uint64_t input_out = 0;
    std::uint64_t psum_out = 0;
    if (reset != 0) {
      weight_reg_next = 0;
      input_out_reg_next = 0;
      psum_out_reg_next = 0;
    } else {
      weight_reg_next = (load_weight != 0) ? (weight & mask_of(P::kDataWidth)) : weight_reg;
      if (valid != 0) {
        // Unsigned modulo 2**DATA_WIDTH: both the product and the sum wrap.
        const std::uint64_t product = (input_in * weight_reg) & mask_of(P::kDataWidth);
        psum_out_reg_next = (psum_in + product) & mask_of(P::kDataWidth);
        input_out_reg_next = input_in & mask_of(P::kDataWidth);
      } else {
        psum_out_reg_next = psum_out_reg;
        input_out_reg_next = input_out_reg;
      }
    }
    input_out = input_out_reg_next;
    psum_out = psum_out_reg_next;
    st.weight_reg = weight_reg_next;
    st.input_out_reg = input_out_reg_next;
    st.psum_out_reg = psum_out_reg_next;
    Response rsp;
    rsp.input_out = input_out;
    rsp.psum_out = psum_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class WeightStationaryPeArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(WeightStationaryPeArch);
  explicit WeightStationaryPeArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = WeightStationaryPeContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace weight_stationary_pe
}  // namespace cbb_sc
