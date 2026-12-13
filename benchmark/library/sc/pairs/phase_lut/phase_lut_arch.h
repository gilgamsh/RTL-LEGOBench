// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `phase_lut`.
//
// RTL: benchmark/library/rtl/phase_lut.sv
// Contract: contracts/phase_rotation_0010.json
//
// Pure combinational phase lookup, transcribed from the RTL's 4096-entry
// case statement.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "phase_lut_params.h"

namespace cbb_sc {
namespace phase_lut {

struct Request {
  std::uint64_t i_data_i = 0;
  std::uint64_t i_data_q = 0;
};

struct Response {
  std::uint64_t o_phase = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_data_i=" << rq.i_data_i
     << "," "i_data_q=" << rq.i_data_q
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_phase=" << rsp.o_phase
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct PhaseLutContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t i_data_i = rq.i_data_i;
    const std::uint64_t i_data_q = rq.i_data_q;
    std::uint64_t o_phase = 0;
    // lut_index = {i_data_i, i_data_q} over all 2^(2*NBW_IN) patterns.
    const std::uint64_t idx = ((i_data_i & mask_of(P::kNbwIn)) << P::kNbwIn) |
                              (i_data_q & mask_of(P::kNbwIn));
    o_phase = kPhaseLut[idx] & mask_of(P::kNbwPhase);
    Response rsp;
    rsp.o_phase = o_phase;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class PhaseLutArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(PhaseLutArch);
  explicit PhaseLutArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(PhaseLutContractView<P>::apply(rq));
    }
  }
};

}  // namespace phase_lut
}  // namespace cbb_sc
