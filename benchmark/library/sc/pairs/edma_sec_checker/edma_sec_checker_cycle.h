// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `edma_sec_checker`.
//
// RTL:      benchmark/library/rtl/edma_sec_checker.sv
// Contract: benchmark/library/contracts/edma_0008.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset (negedge
// nreset), modelled by the nreset.neg() sensitivity.
//
//   Tn.pre  : the four addresses are sampled
//   Tn.edge : the violation register loads the armed mask comparison
//   Tn.post : violation drives the post-edge register
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "edma_sec_checker_params.h"

namespace cbb_sc {
namespace edma_sec_checker {

template <typename P = Params>
class EdmaSecCheckerCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> nreset{"nreset"};
  sc_core::sc_in<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_in<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_in<std::uint64_t> secure_base{"secure_base"};
  sc_core::sc_in<std::uint64_t> secure_mask{"secure_mask"};
  sc_core::sc_out<bool> violation{"violation"};

  SC_HAS_PROCESS(EdmaSecCheckerCycle);
  explicit EdmaSecCheckerCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << nreset.neg();
  }

 private:
  void eval() {
    if (!nreset.read()) {
      violation_ = false;
    } else {
      const std::uint64_t mask = secure_mask.read() & P::kAddrMask;
      const std::uint64_t base = secure_base.read() & P::kAddrMask;
      const bool armed = mask != 0;
      const bool src_out = ((srcaddr.read() & mask) != (base & mask));
      const bool dst_out = ((dstaddr.read() & mask) != (base & mask));
      violation_ = armed && (src_out || dst_out);
    }
    violation.write(violation_);
  }

  bool violation_ = false;
};

}  // namespace edma_sec_checker
}  // namespace cbb_sc
