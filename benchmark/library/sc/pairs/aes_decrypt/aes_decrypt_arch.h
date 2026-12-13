// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `aes_decrypt`.
//
// RTL:      benchmark/library/rtl/aes_decrypt.sv
// Contract: none of its own (contracts/AES_encryption_decryption_0018.json
//           covers `padding_top`). Recorded in pair.json.
//
// Architecture-level companion: one 128-bit ciphertext block in, one plaintext
// block out, per FIPS-197 §5.3.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_decrypt_params.h"

namespace cbb_sc {
namespace aes_decrypt {

struct AesRequest {
  aes::Key256 key;
  aes::Block128 data;
};

struct AesResponse {
  aes::Block128 data;
};

inline std::ostream& operator<<(std::ostream& os, const AesRequest& request) {
  return os << "AesRequest{key=" << request.key << ",data=" << request.data << "}";
}

inline std::ostream& operator<<(std::ostream& os, const AesResponse& response) {
  return os << "AesResponse{data=" << response.data << "}";
}

template <typename P = Params>
struct AesDecryptContractView {
  static AesResponse apply(const AesRequest& request) {
    AesResponse response;
    response.data = aes::decrypt_block_256(request.key, request.data);
    return response;
  }
};

template <typename P = Params>
class AesDecryptArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<AesRequest> req{"req"};
  sc_core::sc_fifo_out<AesResponse> rsp{"rsp"};

  SC_HAS_PROCESS(AesDecryptArch);
  explicit AesDecryptArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const AesRequest request = req.read();
      const AesResponse response = AesDecryptContractView<P>::apply(request);
      wait((P::kKeyExpandCycles + P::kRoundCount) * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace aes_decrypt
}  // namespace cbb_sc
