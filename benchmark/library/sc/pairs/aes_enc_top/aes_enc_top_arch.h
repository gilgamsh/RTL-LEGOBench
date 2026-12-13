// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `aes_enc_top`.
//
// RTL:      benchmark/library/rtl/aes_enc_top.sv
// Contract: contracts/AES_encryption_decryption_0018.json describes the
//           `padding_top` module in the same family, not this one. Recorded in
//           pair.json.
//
// Architecture-level companion: one block in, one block out, for each of the
// six cipher modes the RTL implements. The chaining state (IV) is an explicit
// input here rather than internal state, which is what makes the mode
// arithmetic checkable without simulating the handshake.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_enc_top_params.h"

namespace cbb_sc {
namespace aes_enc_top {

struct AesTopRequest {
  aes::Key256 key;
  aes::Block128 plaintext;
  aes::Block128 iv;
  std::uint8_t mode = kAesEcb;
  std::uint32_t counter = 0;
};

struct AesTopResponse {
  aes::Block128 ciphertext;
  aes::Block128 next_iv;
};

inline std::ostream& operator<<(std::ostream& os, const AesTopRequest& request) {
  return os << "AesTopRequest{mode=" << aes_mode_name(request.mode)
            << ",counter=" << request.counter << ",pt=" << request.plaintext
            << ",iv=" << request.iv << "}";
}

inline std::ostream& operator<<(std::ostream& os, const AesTopResponse& response) {
  return os << "AesTopResponse{ct=" << response.ciphertext
            << ",next_iv=" << response.next_iv << "}";
}

template <typename P = Params>
struct AesTopContractView {
  static AesTopResponse apply(const AesTopRequest& request) {
    AesTopResponse response;
    switch (request.mode) {
      case kAesCbc:
      case kAesPcbc: {
        const aes::Block128 mixed = xor_block(request.plaintext, request.iv);
        response.ciphertext = aes::encrypt_block_256(request.key, mixed);
        response.next_iv = (request.mode == kAesPcbc)
                               ? xor_block(request.plaintext, response.ciphertext)
                               : response.ciphertext;
        break;
      }
      case kAesCfb: {
        const aes::Block128 enc = aes::encrypt_block_256(request.key, request.iv);
        response.ciphertext = xor_block(request.plaintext, enc);
        response.next_iv = response.ciphertext;
        break;
      }
      case kAesOfb: {
        const aes::Block128 enc = aes::encrypt_block_256(request.key, request.iv);
        response.ciphertext = xor_block(request.plaintext, enc);
        response.next_iv = enc;
        break;
      }
      case kAesCtr: {
        const aes::Block128 enc =
            aes::encrypt_block_256(request.key, ctr_block(request.iv, request.counter));
        response.ciphertext = xor_block(request.plaintext, enc);
        response.next_iv = request.iv;
        break;
      }
      case kAesEcb:
      default: {
        response.ciphertext = aes::encrypt_block_256(request.key, request.plaintext);
        response.next_iv = request.iv;
        break;
      }
    }
    return response;
  }
};

}  // namespace aes_enc_top
}  // namespace cbb_sc
