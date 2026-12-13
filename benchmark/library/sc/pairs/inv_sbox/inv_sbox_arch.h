// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `inv_sbox`.
//
// RTL:      benchmark/library/rtl/inv_sbox.sv
// Contract: none in benchmark/library/contracts (inv_sboxes.json describes the DES
//           S1..S8 modules, not this AES table). Recorded in pair.json.
//
// `inv_sbox` is a purely combinational byte substitution with no clock, no reset
// and no internal state, so M_A and M_P are the same function and differ only
// in their interface: M_A is a transactional view, M_P a signal-level one.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "aes_tables.h"
#include "../../common/cbb_sc_common.h"
#include "inv_sbox_params.h"

namespace cbb_sc {
namespace inv_sbox {

struct InvSBoxRequest {
  std::uint8_t data = 0;
};

struct InvSBoxResponse {
  std::uint8_t data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const InvSBoxRequest& request) {
  return os << "InvSBoxRequest{data=0x" << std::hex << static_cast<int>(request.data)
            << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const InvSBoxResponse& response) {
  return os << "InvSBoxResponse{data=0x" << std::hex
            << static_cast<int>(response.data) << std::dec << "}";
}

template <typename P = Params>
struct InvSBoxContractView {
  static InvSBoxResponse apply(const InvSBoxRequest& request) {
    InvSBoxResponse response;
    response.data = aes::kInvSBox[request.data];
    return response;
  }
};

template <typename P = Params>
class InvSBoxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<InvSBoxRequest> req{"req"};
  sc_core::sc_fifo_out<InvSBoxResponse> rsp{"rsp"};

  // Combinational: no pipeline latency.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(InvSBoxArch);
  explicit InvSBoxArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      rsp.write(InvSBoxContractView<P>::apply(req.read()));
    }
  }
};

}  // namespace inv_sbox
}  // namespace cbb_sc
