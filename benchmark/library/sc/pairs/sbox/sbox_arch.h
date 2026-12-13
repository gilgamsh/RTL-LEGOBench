// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `sbox`.
//
// RTL:      benchmark/library/rtl/sbox.sv
// Contract: none in benchmark/library/contracts (sboxes.json describes the DES
//           S1..S8 modules, not this AES table). Recorded in pair.json.
//
// `sbox` is a purely combinational byte substitution with no clock, no reset
// and no internal state, so M_A and M_P are the same function and differ only
// in their interface: M_A is a transactional view, M_P a signal-level one.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "aes_tables.h"
#include "../../common/cbb_sc_common.h"
#include "sbox_params.h"

namespace cbb_sc {
namespace sbox {

struct SBoxRequest {
  std::uint8_t data = 0;
};

struct SBoxResponse {
  std::uint8_t data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const SBoxRequest& request) {
  return os << "SBoxRequest{data=0x" << std::hex << static_cast<int>(request.data)
            << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SBoxResponse& response) {
  return os << "SBoxResponse{data=0x" << std::hex
            << static_cast<int>(response.data) << std::dec << "}";
}

template <typename P = Params>
struct SBoxContractView {
  static SBoxResponse apply(const SBoxRequest& request) {
    SBoxResponse response;
    response.data = aes::kSBox[request.data];
    return response;
  }
};

template <typename P = Params>
class SBoxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SBoxRequest> req{"req"};
  sc_core::sc_fifo_out<SBoxResponse> rsp{"rsp"};

  // Combinational: no pipeline latency.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(SBoxArch);
  explicit SBoxArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      rsp.write(SBoxContractView<P>::apply(req.read()));
    }
  }
};

}  // namespace sbox
}  // namespace cbb_sc
