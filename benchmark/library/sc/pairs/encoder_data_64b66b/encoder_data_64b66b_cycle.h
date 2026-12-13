// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `encoder_data_64b66b`.
//
// RTL:      benchmark/library/rtl/encoder_data_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Cycle-accurate companion with a SYNCHRONOUS ACTIVE-HIGH reset: there is no
// reset edge in the sensitivity list, the reset is applied inside the posedge
// eval, matching `always_ff @(posedge clk_in)`.
//
//   Tn.pre  : data/control sampled
//   Tn.edge : sync_word and encoded_data both load from the pre-edge input
//   Tn.post : the 66-bit encoder_data_out drives as two fields, sync_word and
//             encoded_data (66 bits do not fit in a 64-bit port)
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "encoder_data_64b66b_params.h"

namespace cbb_sc {
namespace encoder_data_64b66b {

template <typename P = Params>
class EncoderDataCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> control_in{"control_in"};
  sc_core::sc_out<std::uint64_t> data_out_sync{"data_out_sync"};
  sc_core::sc_out<std::uint64_t> data_out_payload{"data_out_payload"};

  SC_HAS_PROCESS(EncoderDataCycle);
  explicit EncoderDataCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    if (rst.read()) {
      sync_word_ = 0;
      encoded_data_ = 0;
    } else if ((control_in.read() & P::kControlMask) == 0) {
      sync_word_ = P::kDataSync;
      encoded_data_ = data_in.read() & P::kDataMask;
    } else {
      sync_word_ = P::kControlSync;
      encoded_data_ = 0;
    }
    data_out_sync.write(sync_word_ & mask_of(P::kSyncWidth));
    data_out_payload.write(encoded_data_ & P::kDataMask);
  }

  std::uint64_t sync_word_ = 0;
  std::uint64_t encoded_data_ = 0;
};

}  // namespace encoder_data_64b66b
}  // namespace cbb_sc
