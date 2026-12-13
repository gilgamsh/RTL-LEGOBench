// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `oh_mux3`.
//
// RTL: benchmark/library/rtl/oh_mux3.sv
//
// The RTL has no clock and no state (a single always @(*) / always_comb
// block), so M_P is a combinational SC_METHOD sensitive to the input ports
// only.  The body below is a literal transcription of the RTL.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "oh_mux3_params.h"

namespace cbb_sc {
namespace oh_mux3 {

template <typename P = Params>
class OhMux3Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> sel0{"sel0"};
  sc_core::sc_in<std::uint64_t> sel1{"sel1"};
  sc_core::sc_in<std::uint64_t> sel2{"sel2"};
  sc_core::sc_in<std::uint64_t> in0{"in0"};
  sc_core::sc_in<std::uint64_t> in1{"in1"};
  sc_core::sc_in<std::uint64_t> in2{"in2"};
  sc_core::sc_out<std::uint64_t> out{"out"};

  SC_HAS_PROCESS(OhMux3Cycle);
  explicit OhMux3Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << sel0 << sel1 << sel2 << in0 << in1 << in2;
  }

 private:
  void eval() {
    const std::uint64_t sel0 = this->sel0.read();
    const std::uint64_t sel1 = this->sel1.read();
    const std::uint64_t sel2 = this->sel2.read();
    const std::uint64_t in0 = this->in0.read();
    const std::uint64_t in1 = this->in1.read();
    const std::uint64_t in2 = this->in2.read();
    std::uint64_t out = 0;
    // One-hot mux.  The RTL is a plain OR of ANDs, so overlapping select lines
    // OR the inputs together rather than prioritising one.
    out = (((sel0 ? mask_of(P::kDw) : 0u) & in0) |
           ((sel1 ? mask_of(P::kDw) : 0u) & in1) |
           ((sel2 ? mask_of(P::kDw) : 0u) & in2)) & mask_of(P::kDw);
    this->out.write(out);
  }
};

}  // namespace oh_mux3
}  // namespace cbb_sc
