// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `awgn`.
//
// RTL: benchmark/library/rtl/awgn.sv
// Contract: contracts/dynamic_equalizer_0008.json
//
// Deterministic 16-entry noise LUT scaled by noise_scale and added to the
// input.  `noise_index` selects the entry (4 bits, so it cannot overflow).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "awgn_params.h"

namespace cbb_sc {
namespace awgn {

struct Request {
  std::uint64_t noise_index = 0;
  std::uint64_t signal_in = 0;
  std::uint64_t noise_scale = 0;
};

struct Response {
  std::uint64_t signal_out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "noise_index=" << rq.noise_index
     << "," "signal_in=" << rq.signal_in
     << "," "noise_scale=" << rq.noise_scale
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "signal_out=" << rsp.signal_out
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct AwgnContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t noise_index = rq.noise_index;
    const std::uint64_t signal_in = rq.signal_in;
    const std::uint64_t noise_scale = rq.noise_scale;
    std::uint64_t signal_out = 0;
    static constexpr std::int64_t kNoiseLut[16] = {
        2048, -1024, 128, -3072, 1024, -2048, 3072, -128,
        0, 512, -512, 256, -256, 768, -768, 0};
    const std::int64_t lut = kNoiseLut[noise_index & 0xF];
    const std::int64_t scale = sign_extend(noise_scale, P::kDataWidth);
    const std::int64_t signal = sign_extend(signal_in, P::kDataWidth);
    // scaled_noise is 2*DATA_WIDTH bits; the shift right is arithmetic.
    const std::int64_t scaled_noise = wrap_signed(lut * scale, 2 * P::kDataWidth);
    const std::int64_t signal_sum =
        wrap_signed(signal + (scaled_noise >> 13), 2 * P::kDataWidth);
    signal_out = static_cast<std::uint64_t>(signal_sum) & mask_of(P::kDataWidth);
    Response rsp;
    rsp.signal_out = signal_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class AwgnArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(AwgnArch);
  explicit AwgnArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(AwgnContractView<P>::apply(rq));
    }
  }
};

}  // namespace awgn
}  // namespace cbb_sc
