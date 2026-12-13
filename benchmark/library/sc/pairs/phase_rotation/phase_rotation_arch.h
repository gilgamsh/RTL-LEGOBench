// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `phase_rotation`.
//
// RTL:      benchmark/library/rtl/phase_rotation.sv
// Contract: benchmark/library/contracts/phase_rotation_0010.json
//
// Architecture-level companion: exposes the contract surface (complex rotation
// arithmetic, widths, one-cycle latency) and resolves one rotation per
// transaction.  It does not model the input register; that is M_P's job.
//
// Contract/RTL note: the contract only names the module as part of the
// phase_rotation_0010 pipeline and gives NBW_OUT = NBW_IN*4; the frozen RTL
// itself parameterizes NBW_OUT_DATA = NBW_SUM = NBW_IN_DATA + NBW_COS + 1.
// The pair models the RTL.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "phase_rotation_params.h"

namespace cbb_sc {
namespace phase_rotation {

// Sign-extend a raw `width`-bit pattern to a 64-bit signed integer.
constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

// Truncate to `width` bits and reinterpret as signed (Verilog context width).
constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

struct RotationRequest {
  std::uint64_t data_re = 0;
  std::uint64_t data_im = 0;
  std::uint64_t cos_value = 0;
  std::uint64_t sin_value = 0;
};

struct RotationResponse {
  std::uint64_t data_re = 0;
  std::uint64_t data_im = 0;
};

inline std::ostream& operator<<(std::ostream& os, const RotationRequest& request) {
  return os << "RotationRequest{re=" << static_cast<std::int64_t>(request.data_re)
            << ",im=" << static_cast<std::int64_t>(request.data_im)
            << ",cos=" << static_cast<std::int64_t>(request.cos_value)
            << ",sin=" << static_cast<std::int64_t>(request.sin_value) << "}";
}

inline std::ostream& operator<<(std::ostream& os, const RotationResponse& response) {
  return os << "RotationResponse{re=" << sign_extend(response.data_re, Params::kOutDataWidth)
            << ",im=" << sign_extend(response.data_im, Params::kOutDataWidth) << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct PhaseRotationContractView {
  static RotationResponse apply(const RotationRequest& request) {
    const std::int64_t re = sign_extend(request.data_re, P::kInDataWidth);
    const std::int64_t im = sign_extend(request.data_im, P::kInDataWidth);
    const std::int64_t cs = sign_extend(request.cos_value, P::kCosWidth);
    const std::int64_t sn = sign_extend(request.sin_value, P::kCosWidth);

    // RTL: data_a = cos*re, data_b = sin*im, data_c = sin*re, data_d = cos*im
    // (all NBW_MULT signed), sum_1 = data_a - data_b, sum_2 = data_c + data_d.
    const std::int64_t a = wrap_signed(cs * re, P::kMultWidth);
    const std::int64_t b = wrap_signed(sn * im, P::kMultWidth);
    const std::int64_t c = wrap_signed(sn * re, P::kMultWidth);
    const std::int64_t d = wrap_signed(cs * im, P::kMultWidth);

    RotationResponse response;
    response.data_re =
        static_cast<std::uint64_t>(wrap_signed(a - b, P::kSumWidth)) & mask_of(P::kOutDataWidth);
    response.data_im =
        static_cast<std::uint64_t>(wrap_signed(c + d, P::kSumWidth)) & mask_of(P::kOutDataWidth);
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class PhaseRotationArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<RotationRequest> req{"req"};
  sc_core::sc_fifo_out<RotationResponse> rsp{"rsp"};

  // Contract-declared latency consumed by the architecture planner.
  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(PhaseRotationArch);
  explicit PhaseRotationArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const RotationRequest request = req.read();
      const RotationResponse response = PhaseRotationContractView<P>::apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace phase_rotation
}  // namespace cbb_sc
