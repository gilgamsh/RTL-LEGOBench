// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `aes_enc_top`.
//
// RTL: benchmark/library/rtl/aes_enc_top.sv
//
// Cycle-accurate companion. It carries a faithful copy of the inner
// `aes_encrypt` core (`CipherCore`, the same logic as pairs/aes_encrypt) plus
// the wrapper's registers. Three RTL properties are modelled literally:
//
//   * the handshake is `i_start & o_done`: a block is accepted only on a cycle
//     where o_done is already high, and o_done drops the following edge;
//   * the inner core sees `start_ff`/`update_key_ff`, i.e. the registered
//     handshake, so it starts one edge after the wrapper accepts;
//   * `plaintext_ff` lives in a reset-less always_ff block, while every other
//     wrapper register is asynchronously reset.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_enc_top_params.h"

namespace cbb_sc {
namespace aes_enc_top {

// The inner `aes_encrypt` core, extracted from pairs/aes_encrypt so this pair
// can reuse it verbatim instead of re-deriving it.
struct CipherCore {
  using State = std::array<std::array<std::uint8_t, 4>, 4>;
  static constexpr int kWords = aes::kWords256;

  void reset() {
    expanded_key_.fill(0);
    for (auto& row : state_) {
      row.fill(0);
    }
    round_ = 0;
    done_ = false;
  }

  static std::uint8_t key_byte(const std::array<std::uint32_t, kWords>& reg, int index,
                               int row) {
    return static_cast<std::uint8_t>(
        reg[static_cast<std::size_t>(index)] >> (8 * (3 - row)));
  }

  State cipher_step(const State& in) const {
    State subbed{};
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        subbed[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            aes::kSBox[in[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]];
      }
    }
    State shifted{};
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            subbed[static_cast<std::size_t>(i)][static_cast<std::size_t>((j + i) % 4)];
      }
    }
    if (round_ == 14) {
      return shifted;
    }
    State mixed{};
    for (int i = 0; i < 4; ++i) {
      const std::uint8_t a0 = shifted[0][static_cast<std::size_t>(i)];
      const std::uint8_t a1 = shifted[1][static_cast<std::size_t>(i)];
      const std::uint8_t a2 = shifted[2][static_cast<std::size_t>(i)];
      const std::uint8_t a3 = shifted[3][static_cast<std::size_t>(i)];
      mixed[0][static_cast<std::size_t>(i)] =
          static_cast<std::uint8_t>(aes::xtime(a0) ^ aes::xtime(a1) ^ a1 ^ a2 ^ a3);
      mixed[1][static_cast<std::size_t>(i)] =
          static_cast<std::uint8_t>(a0 ^ aes::xtime(a1) ^ aes::xtime(a2) ^ a2 ^ a3);
      mixed[2][static_cast<std::size_t>(i)] =
          static_cast<std::uint8_t>(a0 ^ a1 ^ aes::xtime(a2) ^ aes::xtime(a3) ^ a3);
      mixed[3][static_cast<std::size_t>(i)] =
          static_cast<std::uint8_t>(aes::xtime(a0) ^ a0 ^ a1 ^ a2 ^ aes::xtime(a3));
    }
    return mixed;
  }

  // One posedge. Reads only pre-edge values.
  void eval(bool update_key, const aes::Key256& key, bool start,
            const aes::Block128& data) {
    std::array<std::uint32_t, 8> valid_key{};
    for (int i = 0; i < 8; ++i) {
      valid_key[static_cast<std::size_t>(i)] =
          update_key ? key.word[static_cast<std::size_t>(i)]
                     : expanded_key_[static_cast<std::size_t>(i)];
    }
    std::array<std::uint32_t, 4 * aes::kRounds256> step{};
    aes::expansion_step(expanded_key_, step);
    const std::array<std::uint32_t, kWords> next_key =
        aes::expansion_register(valid_key, step);

    const State cipher = cipher_step(state_);
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        const std::size_t ui = static_cast<std::size_t>(i);
        const std::size_t uj = static_cast<std::size_t>(j);
        const std::uint8_t in_byte =
            static_cast<std::uint8_t>(data.word[uj] >> (8 * (3 - i)));
        if (start) {
          const std::uint8_t round0_key =
              update_key ? static_cast<std::uint8_t>(key.word[uj] >> (8 * (3 - i)))
                         : key_byte(expanded_key_, j, i);
          state_nx_[ui][uj] = static_cast<std::uint8_t>(in_byte ^ round0_key);
        } else if (round_ != 0) {
          state_nx_[ui][uj] = static_cast<std::uint8_t>(
              cipher[ui][uj] ^ key_byte(expanded_key_, 4 * round_ + j, i));
        } else {
          state_nx_[ui][uj] = state_[ui][uj];
        }
      }
    }
    const bool next_done = (round_ == 14);

    if (start || (round_ > 0 && round_ < 14)) {
      round_ = static_cast<std::uint8_t>(round_ + 1);
    } else {
      round_ = 0;
    }
    state_ = state_nx_;
    expanded_key_ = next_key;
    done_ = next_done;
  }

  aes::Block128 out() const {
    aes::Block128 block;
    for (int j = 0; j < 4; ++j) {
      std::uint32_t word = 0;
      for (int i = 0; i < 4; ++i) {
        word = (word << 8) |
               state_[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      }
      block.word[static_cast<std::size_t>(j)] = word;
    }
    return block;
  }

  std::array<std::uint32_t, kWords> expanded_key_{};
  State state_{};
  State state_nx_{};
  std::uint8_t round_ = 0;
  bool done_ = false;
};

template <typename P = Params>
class AesEncTopCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_reset_counter{"i_reset_counter"};
  sc_core::sc_in<bool> i_update_iv{"i_update_iv"};
  sc_core::sc_in<aes::Block128> i_iv{"i_iv"};
  sc_core::sc_in<bool> i_update_mode{"i_update_mode"};
  sc_core::sc_in<std::uint64_t> i_mode{"i_mode"};
  sc_core::sc_in<bool> i_update_key{"i_update_key"};
  sc_core::sc_in<aes::Key256> i_key{"i_key"};
  sc_core::sc_in<bool> i_start{"i_start"};
  sc_core::sc_in<aes::Block128> i_plaintext{"i_plaintext"};
  sc_core::sc_out<bool> o_done{"o_done"};
  sc_core::sc_out<aes::Block128> o_ciphertext{"o_ciphertext"};

  SC_HAS_PROCESS(AesEncTopCycle);
  explicit AesEncTopCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  void reset() {
    iv_ = aes::Block128{};
    mode_ = 0;
    plaintext_ = aes::Block128{};
    counter_ = 0;
    key_ = aes::Key256{};
    start_ff_ = false;
    update_key_ff_ = false;
    done_ = true;  // RTL resets o_done high: ready for the first block
    ciphertext_ = aes::Block128{};
    cipher_.reset();
  }

  void eval() {
    if (!rst_async_n.read()) {
      reset();
      drive_outputs();
      return;
    }

    // Inner core outputs are registered, so the wrapper reads their pre-edge
    // values this edge.
    const bool enc_done = cipher_.done_;
    const aes::Block128 enc_out = cipher_.out();

    // Wrapper combinational logic, from pre-edge registers.
    aes::Block128 enc_in;
    aes::Block128 iv_nx;
    aes::Block128 ciphertext;
    switch (mode_) {
      case kAesCbc:
        enc_in = xor_block(plaintext_, iv_);
        iv_nx = enc_out;
        ciphertext = enc_out;
        break;
      case kAesPcbc:
        enc_in = xor_block(plaintext_, iv_);
        iv_nx = xor_block(plaintext_, enc_out);
        ciphertext = enc_out;
        break;
      case kAesCfb:
        enc_in = iv_;
        iv_nx = xor_block(plaintext_, enc_out);
        ciphertext = xor_block(plaintext_, enc_out);
        break;
      case kAesOfb:
        enc_in = iv_;
        iv_nx = enc_out;
        ciphertext = xor_block(plaintext_, enc_out);
        break;
      case kAesCtr:
        enc_in = ctr_block(iv_, counter_);
        iv_nx = iv_;
        ciphertext = xor_block(plaintext_, enc_out);
        break;
      case kAesEcb:
      default:
        enc_in = plaintext_;
        iv_nx = iv_;
        ciphertext = enc_out;
        break;
    }

    const bool accept = i_start.read() && done_;

    // The inner core samples the wrapper's registers, so it must see their
    // pre-edge values, not the ones this edge is about to write.
    const bool prev_start_ff = start_ff_;
    const bool prev_update_key_ff = update_key_ff_;
    const aes::Key256 prev_key = key_;

    // Wrapper registers.
    if (i_update_iv.read()) {
      iv_ = i_iv.read();
    } else if (enc_done) {
      iv_ = iv_nx;
    }
    if (i_update_mode.read()) {
      mode_ = static_cast<std::uint8_t>(i_mode.read() & 0x7u);
    }
    if (enc_done) {
      done_ = true;
      ciphertext_ = ciphertext;
    } else if (accept) {
      done_ = false;
    }
    if (i_reset_counter.read()) {
      counter_ = 0;
    } else if (enc_done && mode_ == kAesCtr) {
      counter_ = static_cast<std::uint32_t>(counter_ + 1);
    }
    start_ff_ = accept;
    update_key_ff_ = accept && i_update_key.read();
    if (accept && i_update_key.read()) {
      key_ = i_key.read();
    }
    if (accept) {
      plaintext_ = i_plaintext.read();
    }

    // Step the inner core with the registered handshake and the enc_in the
    // wrapper computed from pre-edge values.
    cipher_.eval(prev_update_key_ff, prev_key, prev_start_ff, enc_in);

    drive_outputs();
  }

  void drive_outputs() {
    o_ciphertext.write(ciphertext_);
    o_done.write(done_);
  }

  aes::Block128 iv_{};
  std::uint8_t mode_ = 0;
  aes::Block128 plaintext_{};
  std::uint32_t counter_ = 0;
  aes::Key256 key_{};
  bool start_ff_ = false;
  bool update_key_ff_ = false;
  bool done_ = true;
  aes::Block128 ciphertext_{};
  CipherCore cipher_;
};

}  // namespace aes_enc_top
}  // namespace cbb_sc
