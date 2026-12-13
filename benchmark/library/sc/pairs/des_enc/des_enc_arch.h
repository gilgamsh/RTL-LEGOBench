// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `des_enc`.
//
// RTL:      benchmark/library/rtl/des_enc.sv
// Contract: benchmark/library/contracts/des_enc.json
//
// Architecture-level companion: one transaction in, one ciphertext block out,
// annotated with the contract latency. It does not model the 16 pipeline
// registers; that is M_P's job.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "des_common.h"
#include "des_enc_params.h"

namespace cbb_sc {
namespace des_enc {

struct DesRequest {
  bool valid = true;
  std::uint64_t data = 0;
  std::uint64_t key = 0;
};

struct DesResponse {
  bool valid = true;
  std::uint64_t data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DesRequest& request) {
  return os << "DesRequest{data=0x" << std::hex << request.data << ",key=0x"
            << request.key << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DesResponse& response) {
  return os << "DesResponse{data=0x" << std::hex << response.data << std::dec
            << ",valid=" << response.valid << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct DesEncContractView {
  static DesResponse apply(const DesRequest& request) {
    DesResponse response;
    response.valid = request.valid;
    response.data = des::block(request.data, request.key, /*decrypt=*/false);
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DesEncArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DesRequest> req{"req"};
  sc_core::sc_fifo_out<DesResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kPipelineLatency;

  SC_HAS_PROCESS(DesEncArch);
  explicit DesEncArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const DesRequest request = req.read();
      const DesResponse response = DesEncContractView<P>::apply(request);
      wait(P::kPipelineLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace des_enc
}  // namespace cbb_sc
