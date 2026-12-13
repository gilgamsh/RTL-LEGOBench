// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `saturation`.
//
// RTL: benchmark/library/rtl/saturation.sv
// Contract: none (no contract JSON for this module)
//
// Signed saturation from NBW_IN to NBW_OUT bits.
// The RTL has no generate branch for NB_TRIM == 0, in which case o_data
// keeps its previous value; the pair parameterizes NB_TRIM = 2.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "saturation_params.h"

namespace cbb_sc {
namespace saturation {

struct Request {
  std::uint64_t i_data = 0;
};

struct Response {
  std::uint64_t o_data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_data=" << rq.i_data
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_data=" << rsp.o_data
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SaturationContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t i_data = rq.i_data;
    std::uint64_t o_data = 0;
    const int trim = P::kInWidth - P::kOutWidth;
    const std::uint64_t sign = (i_data >> (P::kInWidth - 1)) & 1u;
    if (trim == 1) {
      const std::uint64_t keep = (i_data >> (P::kOutWidth - 1)) & 1u;
      if (keep == sign) {
        o_data = i_data & mask_of(P::kOutWidth);
      } else {
        o_data = sign ? (std::uint64_t{1} << (P::kOutWidth - 1)) : (mask_of(P::kOutWidth) >> 1);
      }
    } else if (trim > 1) {
      const std::uint64_t high = (i_data >> (P::kOutWidth - 1)) & mask_of(trim);
      const std::uint64_t want = sign ? mask_of(trim) : 0;
      if (high == want) {
        o_data = i_data & mask_of(P::kOutWidth);
      } else {
        o_data = sign ? (std::uint64_t{1} << (P::kOutWidth - 1)) : (mask_of(P::kOutWidth) >> 1);
      }
    }
    Response rsp;
    rsp.o_data = o_data;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SaturationArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(SaturationArch);
  explicit SaturationArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(SaturationContractView<P>::apply(rq));
    }
  }
};

}  // namespace saturation
}  // namespace cbb_sc
