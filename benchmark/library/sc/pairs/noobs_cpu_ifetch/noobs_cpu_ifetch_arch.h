// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `noobs_cpu_ifetch` (module `ifetch`).
//
// RTL:      benchmark/library/rtl/noobs_cpu_ifetch.v
// Contract: none covers this module. Recorded in pair.json.
//
// Architecture-level companion: the program-counter / instruction-fetch
// contract, stated as a next-address function rather than as registers. It is
// what the control unit assumes when it asserts branch/ret_addr/ifetch_en.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_ifetch_params.h"

namespace cbb_sc {
namespace noobs_cpu_ifetch {

struct FetchRequest {
  std::uint64_t pc = 0;
  bool fetch_en = false;
  bool branch = false;
  bool ret_addr_en = false;
  std::uint64_t tgt_addr = 0;
  std::uint64_t ret_addr = 0;
};

struct FetchResponse {
  std::uint64_t next_pc = 0;  // PC after the edge
  std::uint64_t inst_addr = 0;
};

inline std::ostream& operator<<(std::ostream& os, const FetchRequest& request) {
  return os << "FetchRequest{pc=" << request.pc << ",fetch_en=" << request.fetch_en
            << ",branch=" << request.branch << ",ret_addr_en=" << request.ret_addr_en
            << ",tgt=0x" << std::hex << request.tgt_addr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const FetchResponse& response) {
  return os << "FetchResponse{next_pc=" << response.next_pc << ",inst_addr=0x"
            << std::hex << response.inst_addr << std::dec << "}";
}

// Contract view. Note the +1 offsets: the RTL pre-increments the target and
// return addresses, which is an 8-bit-CPU quirk (instructions are one byte and
// the PC is incremented before use).
template <typename P = Params>
struct IfetchContractView {
  static FetchResponse apply(const FetchRequest& request) {
    FetchResponse response;
    const std::uint64_t pc = request.pc & P::kAddrMask;
    const std::uint64_t next = (pc + 1) & P::kAddrMask;
    std::uint64_t pc_next = pc;
    if (request.fetch_en) {
      if (request.branch) {
        pc_next = (request.tgt_addr + 1) & P::kAddrMask;
      } else if (request.ret_addr_en) {
        pc_next = request.ret_addr & P::kAddrMask;
      } else {
        pc_next = next;
      }
    }
    response.next_pc = pc_next;
    // The RTL drives inst_addr from the PC *register*, which has just
    // committed, so the address presented after the edge is based on the new PC.
    response.inst_addr =
        (request.branch ? request.tgt_addr : pc_next) & P::kAddrMask;
    return response;
  }
};

}  // namespace noobs_cpu_ifetch
}  // namespace cbb_sc
