// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `oh_mux3`.
//
// RTL: benchmark/library/rtl/oh_mux3.sv
// Contract: contracts/edma_0008.json
//
// Pure combinational one-hot multiplexer.  Overlapping selects OR their
// inputs together (the RTL has no priority).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "oh_mux3_params.h"

namespace cbb_sc {
namespace oh_mux3 {

struct Request {
  std::uint64_t sel0 = 0;
  std::uint64_t sel1 = 0;
  std::uint64_t sel2 = 0;
  std::uint64_t in0 = 0;
  std::uint64_t in1 = 0;
  std::uint64_t in2 = 0;
};

struct Response {
  std::uint64_t out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "sel0=" << rq.sel0
     << "," "sel1=" << rq.sel1
     << "," "sel2=" << rq.sel2
     << "," "in0=" << rq.in0
     << "," "in1=" << rq.in1
     << "," "in2=" << rq.in2
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "out=" << rsp.out
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct OhMux3ContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t sel0 = rq.sel0;
    const std::uint64_t sel1 = rq.sel1;
    const std::uint64_t sel2 = rq.sel2;
    const std::uint64_t in0 = rq.in0;
    const std::uint64_t in1 = rq.in1;
    const std::uint64_t in2 = rq.in2;
    std::uint64_t out = 0;
    // One-hot mux.  The RTL is a plain OR of ANDs, so overlapping select lines
    // OR the inputs together rather than prioritising one.
    out = (((sel0 ? mask_of(P::kDw) : 0u) & in0) |
           ((sel1 ? mask_of(P::kDw) : 0u) & in1) |
           ((sel2 ? mask_of(P::kDw) : 0u) & in2)) & mask_of(P::kDw);
    Response rsp;
    rsp.out = out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class OhMux3Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(OhMux3Arch);
  explicit OhMux3Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(OhMux3ContractView<P>::apply(rq));
    }
  }
};

}  // namespace oh_mux3
}  // namespace cbb_sc
