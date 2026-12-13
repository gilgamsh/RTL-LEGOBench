// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `jpeg_runlength_rzs`.
//
// RTL:      benchmark/library/rtl/jpeg_runlength_rzs.sv
// Contract: benchmark/library/contracts/jpeg_runlength_enc_0001.json
//
// Architecture-level companion: a one-deep event-preserving suppression
// stage. Architecturally the symbol (rlen, size, amp, den, dc) is delayed by
// one enabled edge; bubbles are the den=0 cycles. Exposed untimed.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "jpeg_runlength_rzs_params.h"

namespace cbb_sc {
namespace jpeg_runlength_rzs {

struct RzsSymbol {
  std::uint64_t rlen = 0;
  std::uint64_t size = 0;
  std::uint64_t amp = 0;
  bool den = false;
  bool dc = false;
};

inline std::ostream& operator<<(std::ostream& os, const RzsSymbol& symbol) {
  return os << "RzsSymbol{rlen=" << symbol.rlen << ",size=" << symbol.size
            << ",amp=" << symbol.amp << ",den=" << symbol.den
            << ",dc=" << symbol.dc << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct RzsContractView {
  static constexpr int kLatencyCycles = 1;

  struct StepView {
    RzsSymbol out;

    void reset() { out = RzsSymbol{}; }

    RzsSymbol step(bool reset, bool enable, const RzsSymbol& in) {
      if (reset) {
        out = RzsSymbol{};
      } else if (enable) {
        out = in;
        out.rlen &= P::kSymbolMask;
        out.size &= P::kSymbolMask;
        out.amp &= P::kCoeffMask;
      }
      return out;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class JpegRunlengthRzsArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<RzsSymbol> req{"req"};
  sc_core::sc_fifo_out<RzsSymbol> rsp{"rsp"};

  static constexpr int kLatencyCycles = RzsContractView<P>::kLatencyCycles;

  SC_HAS_PROCESS(JpegRunlengthRzsArch);
  explicit JpegRunlengthRzsArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const RzsSymbol symbol = req.read();
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(symbol);
    }
  }
};

}  // namespace jpeg_runlength_rzs
}  // namespace cbb_sc
