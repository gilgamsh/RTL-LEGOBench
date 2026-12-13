// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `edma_sec_checker`.
//
// RTL:      benchmark/library/rtl/edma_sec_checker.sv
// Contract: benchmark/library/contracts/edma_0008.json
//
// Architecture-level companion: the contract view is "is this transfer inside
// the secure window?". Both endpoints must match secure_base on the masked bits
// and the mask must be non-zero for the checker to be armed at all.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "edma_sec_checker_params.h"

namespace cbb_sc {
namespace edma_sec_checker {

struct SecRequest {
  bool nreset = false;          // asynchronous active-low reset
  std::uint64_t srcaddr = 0;
  std::uint64_t dstaddr = 0;
  std::uint64_t secure_base = 0;
  std::uint64_t secure_mask = 0;
};

struct SecResponse {
  bool violation = false;
};

inline std::ostream& operator<<(std::ostream& os, const SecRequest& request) {
  return os << "SecRequest{nreset=" << request.nreset << ",src=0x" << std::hex
            << request.srcaddr << ",dst=0x"
            << request.dstaddr << ",base=0x" << request.secure_base << ",mask=0x"
            << request.secure_mask << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SecResponse& response) {
  return os << "SecResponse{violation=" << response.violation << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct EdmaSecCheckerContractView {
  bool violation = false;

  SecResponse apply(const SecRequest& request) {
    if (!request.nreset) {
      violation = false;
      SecResponse cleared;
      cleared.violation = false;
      return cleared;
    }
    const std::uint64_t mask = request.secure_mask & P::kAddrMask;
    const std::uint64_t base = request.secure_base & P::kAddrMask;
    const bool armed = mask != 0;
    const bool src_out = ((request.srcaddr & mask) != (base & mask));
    const bool dst_out = ((request.dstaddr & mask) != (base & mask));
    violation = armed && (src_out || dst_out);
    SecResponse response;
    response.violation = violation;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EdmaSecCheckerArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SecRequest> req{"req"};
  sc_core::sc_fifo_out<SecResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(EdmaSecCheckerArch);
  explicit EdmaSecCheckerArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    EdmaSecCheckerContractView<P> view;
    while (true) {
      const SecResponse response = view.apply(req.read());
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace edma_sec_checker
}  // namespace cbb_sc
