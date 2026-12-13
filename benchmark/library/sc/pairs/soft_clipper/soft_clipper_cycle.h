// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `soft_clipper`.
//
// RTL: benchmark/library/rtl/soft_clipper.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "soft_clipper_params.h"

namespace cbb_sc {
namespace soft_clipper {

template <typename P = Params>
class SoftClipperCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> in_signal{"in_signal"};
  sc_core::sc_out<std::uint64_t> out_signal{"out_signal"};

  SC_HAS_PROCESS(SoftClipperCycle);
  explicit SoftClipperCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << in_signal;
  }

 private:
  void eval() {
    const std::uint64_t in_signal = this->in_signal.read();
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
    this->out_signal.write(out_signal);
  }
};

}  // namespace soft_clipper
}  // namespace cbb_sc
