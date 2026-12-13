// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `soft_clipper`.
//
// RTL: benchmark/library/rtl/soft_clipper.sv
// Contract: none (no contract JSON for this module)
//
// Saturating soft clipper: out = in - (in*in >>> 10), clamped to +/-CLIP_MAX.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "soft_clipper_params.h"

namespace cbb_sc {
namespace soft_clipper {

struct Request {
  std::uint64_t in_signal = 0;
};

struct Response {
  std::uint64_t out_signal = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "in_signal=" << rq.in_signal
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "out_signal=" << rsp.out_signal
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SoftClipperContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t in_signal = rq.in_signal;
    std::uint64_t out_signal = 0;
    // RTL: localparam CLIP_MAX = (WIDTH == 16) ? 16'sd20480 : (1 <<< (WIDTH-2));
    const std::int64_t clip_max =
        (P::kWidth == 16) ? 20480 : (std::int64_t{1} << (P::kWidth - 2));
    const std::int64_t clip_min = -clip_max;
    const std::int64_t in = sign_extend(in_signal, P::kWidth);
    // The assignment context (2*WIDTH) propagates through the shift, so the
    // square is formed at 2*WIDTH bits.
    const std::int64_t shaped =
        wrap_signed(in - (wrap_signed(in * in, 2 * P::kWidth) >> 10), 2 * P::kWidth);
    if (in > clip_max || shaped > clip_max) {
      out_signal = static_cast<std::uint64_t>(clip_max) & mask_of(P::kWidth);
    } else if (in < clip_min || shaped < clip_min) {
      out_signal = static_cast<std::uint64_t>(clip_min) & mask_of(P::kWidth);
    } else {
      out_signal = static_cast<std::uint64_t>(shaped) & mask_of(P::kWidth);
    }
    Response rsp;
    rsp.out_signal = out_signal;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SoftClipperArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(SoftClipperArch);
  explicit SoftClipperArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(SoftClipperContractView<P>::apply(rq));
    }
  }
};

}  // namespace soft_clipper
}  // namespace cbb_sc
