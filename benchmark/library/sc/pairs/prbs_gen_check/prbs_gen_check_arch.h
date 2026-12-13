// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `prbs_gen_check`.
//
// RTL:      benchmark/library/rtl/prbs_gen_check.sv
// Contract: benchmark/library/contracts/prbs_0001.json
//
// Architecture-level view: one WIDTH-bit word per clock. The feedback bit for
// each bit slot is state[POLY_LENGTH-POLY_TAP] xor state[0]; the state shifts
// right and takes either the feedback (generator) or the incoming bit
// (checker) at the top. data_out is always feedback xor data_in, which is why a
// generator must be fed zeros.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "prbs_gen_check_params.h"

namespace cbb_sc {
namespace prbs_gen_check {

struct PrbsRequest {
  bool rst = false;
  std::uint64_t data_in = 0;
};

struct PrbsResponse {
  std::uint64_t data_out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const PrbsRequest& request) {
  return os << "PrbsRequest{rst=" << request.rst << ",data_in=0x" << std::hex
            << request.data_in << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const PrbsResponse& response) {
  return os << "PrbsResponse{data_out=0x" << std::hex << response.data_out << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = ParamsT<0>>
struct PrbsContractView {
  std::uint64_t state = P::kStateMask;

  PrbsResponse apply(const PrbsRequest& request) {
    if (request.rst) {
      state = P::kStateMask;
      PrbsResponse response;
      response.data_out = P::kWidthMask;
      return response;
    }
    std::uint64_t work = state;
    std::uint64_t mismatch = 0;
    for (int i = 0; i < P::kWidth; ++i) {
      const std::uint64_t feedback =
          ((work >> P::kFeedbackBit) ^ work) & 1u;
      const std::uint64_t in_bit = (request.data_in >> i) & 1u;
      mismatch |= (feedback ^ in_bit) << i;
      const std::uint64_t shifted = (P::kCheckMode == 0) ? feedback : in_bit;
      work = (work >> 1) | (shifted << (P::kPolyLength - 1));
    }
    state = work & P::kStateMask;
    PrbsResponse response;
    response.data_out = mismatch & P::kWidthMask;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = ParamsT<0>>
class PrbsGenCheckArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<PrbsRequest> req{"req"};
  sc_core::sc_fifo_out<PrbsResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(PrbsGenCheckArch);
  explicit PrbsGenCheckArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    PrbsContractView<P> view;
    while (true) {
      const PrbsRequest request = req.read();
      const PrbsResponse response = view.apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace prbs_gen_check
}  // namespace cbb_sc
