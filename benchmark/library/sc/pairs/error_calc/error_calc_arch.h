// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `error_calc`.
//
// RTL: benchmark/library/rtl/error_calc.sv
// Contract: none (no contract JSON for this module)
//
// MCMA error term.  `desired_real`/`desired_imag` are declared by the RTL
// but never read, so they do not affect the outputs.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "error_calc_params.h"

namespace cbb_sc {
namespace error_calc {

struct Request {
  std::uint64_t data_real = 0;
  std::uint64_t data_imag = 0;
  std::uint64_t desired_real = 0;
  std::uint64_t desired_imag = 0;
};

struct Response {
  std::uint64_t error_real = 0;
  std::uint64_t error_imag = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "data_real=" << rq.data_real
     << "," "data_imag=" << rq.data_imag
     << "," "desired_real=" << rq.desired_real
     << "," "desired_imag=" << rq.desired_imag
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "error_real=" << rsp.error_real
     << "," "error_imag=" << rsp.error_imag
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct ErrorCalcContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t data_real = rq.data_real;
    const std::uint64_t data_imag = rq.data_imag;
    const std::uint64_t desired_real = rq.desired_real;
    const std::uint64_t desired_imag = rq.desired_imag;
    std::uint64_t error_real = 0;
    std::uint64_t error_imag = 0;
    const int dw = P::kDataWidth;
    const int sq_w = 2 * dw;         // DATA_SQ
    const int rad_w = sq_w + 1;      // DATA_RAD
    const int full_w = dw + rad_w;   // ERROR_FULL
    // The `desired_*` ports are declared but never read by the RTL.
    (void)desired_real;
    (void)desired_imag;
    const std::int64_t re = sign_extend(data_real, dw);
    const std::int64_t im = sign_extend(data_imag, dw);
    const std::int64_t re_sq = wrap_signed(re * re, sq_w);
    const std::int64_t im_sq = wrap_signed(im * im, sq_w);
    // 32'h04000000 is an unsigned 32-bit literal, zero-extended into 33 bits.
    const std::int64_t re_rad = wrap_signed(re_sq - 0x04000000LL, rad_w);
    const std::int64_t im_rad = wrap_signed(im_sq - 0x04000000LL, rad_w);
    const std::int64_t re_full = wrap_signed(re_rad * re, full_w);
    const std::int64_t im_full = wrap_signed(im_rad * im, full_w);
    const std::int64_t re_rnd = wrap_signed(re_full << 6, full_w);
    const std::int64_t im_rnd = wrap_signed(im_full << 6, full_w);
    error_real = static_cast<std::uint64_t>(re_rnd >> (full_w - dw)) & mask_of(dw);
    error_imag = static_cast<std::uint64_t>(im_rnd >> (full_w - dw)) & mask_of(dw);
    Response rsp;
    rsp.error_real = error_real;
    rsp.error_imag = error_imag;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ErrorCalcArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(ErrorCalcArch);
  explicit ErrorCalcArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(ErrorCalcContractView<P>::apply(rq));
    }
  }
};

}  // namespace error_calc
}  // namespace cbb_sc
