// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `aes_ke`.
//
// RTL:      benchmark/library/rtl/aes_ke.sv
// Contract: none of its own (contracts/AES_encryption_decryption_0018.json
//           covers `padding_top`, a different module). Recorded in pair.json.
//
// Architecture-level companion: AES-256 key expansion as specified by FIPS-197
// §5.2, one transaction per key. It shares no structure with the RTL's
// wavefront register, which is exactly what makes it useful as the M_A side of
// the pair check.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_ke_params.h"

namespace cbb_sc {
namespace aes_ke {

struct AesKeRequest {
  aes::Key256 key;
};

struct AesKeResponse {
  ExpandedKey expanded_key;
};

inline std::ostream& operator<<(std::ostream& os, const AesKeRequest& request) {
  return os << "AesKeRequest{" << request.key << "}";
}

inline std::ostream& operator<<(std::ostream& os, const AesKeResponse& response) {
  return os << "AesKeResponse{" << response.expanded_key << "}";
}

template <typename P = Params>
struct AesKeContractView {
  static AesKeResponse apply(const AesKeRequest& request) {
    AesKeResponse response;
    response.expanded_key.word = aes::expand_key_256(request.key.word);
    return response;
  }
};

template <typename P = Params>
class AesKeArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<AesKeRequest> req{"req"};
  sc_core::sc_fifo_out<AesKeResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatencyCycles;

  SC_HAS_PROCESS(AesKeArch);
  explicit AesKeArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const AesKeRequest request = req.read();
      const AesKeResponse response = AesKeContractView<P>::apply(request);
      wait(P::kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace aes_ke
}  // namespace cbb_sc
