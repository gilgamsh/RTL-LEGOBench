// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `des_dec`.
//
// RTL:      benchmark/library/rtl/des_dec.sv
// Contract: benchmark/library/contracts/des_dec.json
//
// Architecture-level companion: one ciphertext block in, one plaintext block
// out, annotated with the contract latency. The 16 pipeline registers are M_P's
// job. The architectural function is DES decryption, i.e. the same round
// network as `des_enc` with the key schedule walked backwards — which is also
// what the RTL does, only expressed as a mirrored pipeline instead.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "des_common.h"
#include "des_dec_params.h"

namespace cbb_sc {
namespace des_dec {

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

template <typename P = Params>
struct DesDecContractView {
  static DesResponse apply(const DesRequest& request) {
    DesResponse response;
    response.valid = request.valid;
    response.data = des::block(request.data, request.key, /*decrypt=*/true);
    return response;
  }
};

template <typename P = Params>
class DesDecArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DesRequest> req{"req"};
  sc_core::sc_fifo_out<DesResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kPipelineLatency;

  SC_HAS_PROCESS(DesDecArch);
  explicit DesDecArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const DesRequest request = req.read();
      const DesResponse response = DesDecContractView<P>::apply(request);
      wait(P::kPipelineLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace des_dec
}  // namespace cbb_sc
