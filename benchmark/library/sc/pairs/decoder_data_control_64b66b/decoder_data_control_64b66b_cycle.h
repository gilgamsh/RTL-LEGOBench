// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `decoder_data_control_64b66b`.
//
// RTL:      benchmark/library/rtl/decoder_data_control_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Cycle-accurate companion with a SYNCHRONOUS ACTIVE-HIGH reset. Five
// independent always_ff blocks, each gated by decoder_data_valid_in, are
// modelled as one eval that writes every register from pre-edge values.
//
//   Tn.pre  : valid, the 66-bit line (as three fields) and all registers
//   Tn.edge : each register loads, or holds while valid is low
//   Tn.post : the four outputs are driven; decoder_error_out is the OR of the
//             two pre-edge error registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "decoder_data_control_64b66b_params.h"

namespace cbb_sc {
namespace decoder_data_control_64b66b {

template <typename P = Params>
class DecoderCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> valid{"valid"};
  sc_core::sc_in<std::uint64_t> in_sync{"in_sync"};
  sc_core::sc_in<std::uint64_t> in_type{"in_type"};
  sc_core::sc_in<std::uint64_t> in_payload{"in_payload"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};
  sc_core::sc_out<std::uint64_t> out_control{"out_control"};
  sc_core::sc_out<bool> out_sync_error{"out_sync_error"};
  sc_core::sc_out<bool> out_error{"out_error"};

  SC_HAS_PROCESS(DecoderCycle);
  explicit DecoderCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    if (rst.read()) {
      control_reg_ = 0;
      data_reg_ = 0;
      sync_error_reg_ = false;
      wrong_type_reg_ = false;
      wrong_ctrl_reg_ = false;
    } else if (valid.read()) {
      const std::uint64_t sync = in_sync.read() & P::kSyncMask;
      const std::uint64_t type = in_type.read() & P::kControlMask;
      const std::uint64_t payload = in_payload.read() & P::kPayloadMask;

      control_reg_ = control_out_for(sync, type);
      data_reg_ = data_out_for(sync, type, payload);
      sync_error_reg_ = (sync != P::kDataSync && sync != P::kControlSync);
      wrong_type_reg_ =
          (sync == P::kControlSync) ? !type_field_valid(type) : false;
      wrong_ctrl_reg_ = wrong_ctrl_for(sync, type, payload);
    }
    out_data.write(data_reg_);
    out_control.write(control_reg_);
    out_sync_error.write(sync_error_reg_);
    out_error.write(wrong_ctrl_reg_ || wrong_type_reg_);
  }

  std::uint64_t control_reg_ = 0;
  std::uint64_t data_reg_ = 0;
  bool sync_error_reg_ = false;
  bool wrong_type_reg_ = false;
  bool wrong_ctrl_reg_ = false;
};

}  // namespace decoder_data_control_64b66b
}  // namespace cbb_sc
