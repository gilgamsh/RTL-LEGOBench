// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `gen_cos_sin_lut`.
//
// RTL: benchmark/library/rtl/gen_cos_sin_lut.sv
// Contract: contracts/phase_rotation_0010.json
//
// Pure combinational sine/cosine lookup.  The table is transcribed from the
// RTL's case statement, not recomputed, so any RTL rounding is preserved.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gen_cos_sin_lut_params.h"

namespace cbb_sc {
namespace gen_cos_sin_lut {

struct Request {
  std::uint64_t i_angle = 0;
};

struct Response {
  std::uint64_t o_cos = 0;
  std::uint64_t o_sin = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_angle=" << rq.i_angle
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_cos=" << rsp.o_cos
     << "," "o_sin=" << rsp.o_sin
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct GenCosSinLutContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t i_angle = rq.i_angle;
    std::uint64_t o_cos = 0;
    std::uint64_t o_sin = 0;
    // The RTL is a 128-entry case statement covering every 7-bit pattern, so
    // there is no default arm and no unassigned value.
    const std::uint64_t idx = i_angle & 0x7F;
    o_cos = kCosSinLut[idx][0];
    o_sin = kCosSinLut[idx][1];
    Response rsp;
    rsp.o_cos = o_cos;
    rsp.o_sin = o_sin;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GenCosSinLutArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(GenCosSinLutArch);
  explicit GenCosSinLutArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(GenCosSinLutContractView<P>::apply(rq));
    }
  }
};

}  // namespace gen_cos_sin_lut
}  // namespace cbb_sc
