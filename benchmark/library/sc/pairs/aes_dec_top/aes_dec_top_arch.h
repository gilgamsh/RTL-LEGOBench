// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `aes_dec_top`.
//
// RTL:      benchmark/library/rtl/aes_dec_top.sv
// Contract: contracts/AES_encryption_decryption_0018.json describes the
//           `padding_top` module in the same family, not this one. Recorded in
//           pair.json.
//
// Architecture-level companion: one ciphertext block in, one plaintext block
// out, for each of the six cipher modes. The chaining state is an explicit
// input rather than internal state, so the mode arithmetic is checkable without
// simulating the handshake.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_dec_top_params.h"

namespace cbb_sc {
namespace aes_dec_top {

struct AesTopRequest {
  aes::Key256 key;
  aes::Block128 ciphertext;
  aes::Block128 iv;
  std::uint8_t mode = kAesEcb;
  std::uint32_t counter = 0;
};

struct AesTopResponse {
  aes::Block128 plaintext;
  aes::Block128 next_iv;
};

inline std::ostream& operator<<(std::ostream& os, const AesTopRequest& request) {
  return os << "AesTopRequest{mode=" << aes_mode_name(request.mode)
            << ",counter=" << request.counter << ",ct=" << request.ciphertext
            << ",iv=" << request.iv << "}";
}

inline std::ostream& operator<<(std::ostream& os, const AesTopResponse& response) {
  return os << "AesTopResponse{pt=" << response.plaintext
            << ",next_iv=" << response.next_iv << "}";
}

template <typename P = Params>
struct AesDecTopContractView {
  static AesTopResponse apply(const AesTopRequest& request) {
    AesTopResponse response;
    switch (request.mode) {
      case kAesCbc:
      case kAesPcbc: {
        const aes::Block128 dec =
            aes::decrypt_block_256(request.key, request.ciphertext);
        response.plaintext = aes::xor_block(dec, request.iv);
        // RTL: iv_nx = ciphertext ^ dec_out ^ iv for PCBC, ciphertext for CBC.
        response.next_iv =
            (request.mode == kAesPcbc)
                ? aes::xor_block(
                      aes::xor_block(request.ciphertext, dec), request.iv)
                : request.ciphertext;
        break;
      }
      case kAesCfb: {
        const aes::Block128 enc = aes::encrypt_block_256(request.key, request.iv);
        response.plaintext = aes::xor_block(request.ciphertext, enc);
        response.next_iv = request.ciphertext;
        break;
      }
      case kAesOfb: {
        const aes::Block128 enc = aes::encrypt_block_256(request.key, request.iv);
        response.plaintext = aes::xor_block(request.ciphertext, enc);
        response.next_iv = enc;
        break;
      }
      case kAesCtr: {
        const aes::Block128 enc = aes::encrypt_block_256(
            request.key, aes::ctr_block(request.iv, request.counter));
        response.plaintext = aes::xor_block(request.ciphertext, enc);
        response.next_iv = request.iv;
        break;
      }
      case kAesEcb:
      default: {
        response.plaintext =
            aes::decrypt_block_256(request.key, request.ciphertext);
        response.next_iv = request.iv;
        break;
      }
    }
    return response;
  }
};

}  // namespace aes_dec_top
}  // namespace cbb_sc
