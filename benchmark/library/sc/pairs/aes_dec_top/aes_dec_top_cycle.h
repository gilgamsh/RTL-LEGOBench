// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `aes_dec_top`.
//
// RTL: benchmark/library/rtl/aes_dec_top.sv
//
// Cycle-accurate companion. This RTL is the only one in the library that runs
// two cipher cores at once: `aes_decrypt` serves ECB/CBC/PCBC and `aes_encrypt`
// serves CFB/OFB/CTR. Both are fed the same `dec_in` and both get the key, and a
// combinational `dec_sel` decides which core's done pulse the wrapper waits for.
// That is modelled literally, including the fact that the idle core is still
// stepped every edge.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_dec_top_params.h"

namespace cbb_sc {
namespace aes_dec_top {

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

// The inner `aes_decrypt` core, extracted from pairs/aes_decrypt so this pair
// can reuse it verbatim instead of re-deriving it. Unlike the encrypt core it
// carries its own key-expansion register (the RTL instantiates `aes_ke`).
struct DecCipherCore {
  using State = std::array<std::array<std::uint8_t, 4>, 4>;
  static constexpr int kWords = aes::kWords256;
  static constexpr int kLastRound = 15;
  static constexpr int kKeyStepsBits = 15;

  void reset() {
    expanded_key_.fill(0);
    for (auto& row : state_) {
      row.fill(0);
    }
    round_ = 0;
    steps_ff_ = 0;
    done_ = false;
  }

  static std::uint8_t key_byte(const std::array<std::uint32_t, kWords>& reg, int index,
                               int row) {
    return static_cast<std::uint8_t>(
        reg[static_cast<std::size_t>(index)] >> (8 * (3 - row)));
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

  // One posedge. Reads only pre-edge values.
  void eval(bool start, bool update, const aes::Key256& key, const aes::Block128& data) {
    const bool key_start = start && update;  // RTL: i_start & i_update_key
    key_done_ = ((steps_ff_ >> (kKeyStepsBits - 1)) & 1u) != 0;

    std::array<std::uint32_t, 8> valid_key{};
    for (int i = 0; i < 8; ++i) {
      valid_key[static_cast<std::size_t>(i)] =
          key_start ? key.word[static_cast<std::size_t>(i)]
                    : expanded_key_[static_cast<std::size_t>(i)];
    }
    std::array<std::uint32_t, 4 * aes::kRounds256> step{};
    aes::expansion_step(expanded_key_, step);
    expanded_key_nx_ = aes::expansion_register(valid_key, step);
    steps_nx_ = static_cast<std::uint16_t>(
        ((steps_ff_ << 1) | (key_start ? 1u : 0u)) & 0x7FFFu);

    // AddRoundKey: key index (15 - round_ff), so the round keys run backwards.
    State add_key{};
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        add_key[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            (round_ > 0)
                ? static_cast<std::uint8_t>(
                      state_[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] ^
                      key_byte(expanded_key_, 4 * (kLastRound - round_) + j, i))
                : 0;
      }
    }

    // InvMixColumns over the AddRoundKey result.
    State mixed{};
    for (int i = 0; i < 4; ++i) {
      const std::uint8_t a0 = add_key[0][static_cast<std::size_t>(i)];
      const std::uint8_t a1 = add_key[1][static_cast<std::size_t>(i)];
      const std::uint8_t a2 = add_key[2][static_cast<std::size_t>(i)];
      const std::uint8_t a3 = add_key[3][static_cast<std::size_t>(i)];
      mixed[0][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::gmul(a0, 0x0E) ^ aes::gmul(a1, 0x0B) ^ aes::gmul(a2, 0x0D) ^ aes::gmul(a3, 0x09));
      mixed[1][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::gmul(a0, 0x09) ^ aes::gmul(a1, 0x0E) ^ aes::gmul(a2, 0x0B) ^ aes::gmul(a3, 0x0D));
      mixed[2][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::gmul(a0, 0x0D) ^ aes::gmul(a1, 0x09) ^ aes::gmul(a2, 0x0E) ^ aes::gmul(a3, 0x0B));
      mixed[3][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::gmul(a0, 0x0B) ^ aes::gmul(a1, 0x0D) ^ aes::gmul(a2, 0x09) ^ aes::gmul(a3, 0x0E));
    }

    // InvShiftRows: the first round takes it from AddRoundKey, later rounds
    // from MixColumns.
    const State& source = (round_ == 1) ? add_key : mixed;
    State shifted{};
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            source[static_cast<std::size_t>(i)]
                  [static_cast<std::size_t>(((j - i) % 4 + 4) % 4)];
      }
    }

    State subbed{};
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        subbed[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            aes::kInvSBox[shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]];
      }
    }

    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        const std::size_t ui = static_cast<std::size_t>(i);
        const std::size_t uj = static_cast<std::size_t>(j);
        if (start) {
          state_nx_[ui][uj] =
              static_cast<std::uint8_t>(data.word[uj] >> (8 * (3 - i)));
        } else if (round_ != 0) {
          state_nx_[ui][uj] = (round_ != kLastRound) ? subbed[ui][uj] : add_key[ui][uj];
        } else {
          state_nx_[ui][uj] = state_[ui][uj];
        }
      }
    }
    done_nx_ = (round_ == static_cast<std::uint8_t>(kLastRound));

    if (start) {
      round_ = update ? 0 : 1;
    } else if ((round_ > 0 && round_ < static_cast<std::uint8_t>(kLastRound)) ||
               key_done_) {
      round_ = static_cast<std::uint8_t>(round_ + 1);
    } else {
      round_ = 0;
    }
    state_ = state_nx_;
    expanded_key_ = expanded_key_nx_;
    steps_ff_ = steps_nx_;
    done_ = done_nx_;
  }


  std::array<std::uint32_t, kWords> expanded_key_{};
  std::array<std::uint32_t, kWords> expanded_key_nx_{};
  std::uint16_t steps_ff_ = 0;
  std::uint16_t steps_nx_ = 0;
  bool key_done_ = false;
  State state_{};
  State state_nx_{};
  std::uint8_t round_ = 0;
  bool done_ = false;
  bool done_nx_ = false;
};

template <typename P = Params>
class AesDecTopCycle : public sc_core::sc_module {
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
  sc_core::sc_in<aes::Block128> i_ciphertext{"i_ciphertext"};
  sc_core::sc_out<bool> o_done{"o_done"};
  sc_core::sc_out<aes::Block128> o_plaintext{"o_plaintext"};

  SC_HAS_PROCESS(AesDecTopCycle);
  explicit AesDecTopCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  void reset() {
    iv_ = aes::Block128{};
    mode_ = 0;
    ciphertext_ = aes::Block128{};
    counter_ = 0;
    key_ = aes::Key256{};
    start_enc_ff_ = false;
    start_dec_ff_ = false;
    update_key_ff_ = false;
    done_ = true;
    plaintext_ = aes::Block128{};
    dec_.reset();
    enc_.reset();
  }

  void eval() {
    if (!rst_async_n.read()) {
      reset();
      drive_outputs();
      return;
    }

    // Both cores' outputs are registered: the wrapper reads their pre-edge
    // values this edge.
    const bool dec_done = dec_.done_;
    const bool enc_done = enc_.done_;
    const aes::Block128 dec_out = dec_.out();
    const aes::Block128 enc_out = enc_.out();

    aes::Block128 dec_in;
    aes::Block128 iv_nx;
    aes::Block128 plaintext;
    bool dec_sel = true;
    switch (mode_) {
      case kAesCbc:
        dec_in = ciphertext_;
        iv_nx = ciphertext_;
        plaintext = aes::xor_block(dec_out, iv_);
        dec_sel = true;
        break;
      case kAesPcbc:
        dec_in = ciphertext_;
        iv_nx = aes::xor_block(
            aes::xor_block(ciphertext_, dec_out), iv_);
        plaintext = aes::xor_block(dec_out, iv_);
        dec_sel = true;
        break;
      case kAesCfb:
        dec_in = iv_;
        iv_nx = ciphertext_;
        plaintext = aes::xor_block(ciphertext_, enc_out);
        dec_sel = false;
        break;
      case kAesOfb:
        dec_in = iv_;
        iv_nx = enc_out;
        plaintext = aes::xor_block(ciphertext_, enc_out);
        dec_sel = false;
        break;
      case kAesCtr:
        dec_in = aes::ctr_block(iv_, counter_);
        iv_nx = iv_;
        plaintext = aes::xor_block(ciphertext_, enc_out);
        dec_sel = false;
        break;
      case kAesEcb:
      default:
        dec_in = ciphertext_;
        iv_nx = iv_;
        plaintext = dec_out;
        dec_sel = true;
        break;
    }

    const bool accept = i_start.read() && done_;
    const bool finished = dec_done || enc_done;

    // Pre-edge values for the two cores.
    const bool prev_start_enc = start_enc_ff_;
    const bool prev_start_dec = start_dec_ff_;
    const bool prev_update_key = update_key_ff_;
    const aes::Key256 prev_key = key_;

    if (i_update_iv.read()) {
      iv_ = i_iv.read();
    } else if (finished) {
      iv_ = iv_nx;
    }
    if (i_update_mode.read()) {
      mode_ = static_cast<std::uint8_t>(i_mode.read() & 0x7u);
    }
    if (finished) {
      done_ = true;
      plaintext_ = plaintext;
    } else if (accept) {
      done_ = false;
    }
    if (i_reset_counter.read()) {
      counter_ = 0;
    } else if (finished && mode_ == kAesCtr) {
      counter_ = static_cast<std::uint32_t>(counter_ + 1);
    }
    start_enc_ff_ = accept && !dec_sel;
    start_dec_ff_ = accept && dec_sel;
    update_key_ff_ = accept && i_update_key.read();
    if (accept && i_update_key.read()) {
      key_ = i_key.read();
    }
    if (accept) {
      ciphertext_ = i_ciphertext.read();
    }

    dec_.eval(prev_start_dec, prev_update_key, prev_key, dec_in);
    enc_.eval(prev_update_key, prev_key, prev_start_enc, dec_in);

    drive_outputs();
  }

  void drive_outputs() {
    o_plaintext.write(plaintext_);
    o_done.write(done_);
  }

  aes::Block128 iv_{};
  std::uint8_t mode_ = 0;
  aes::Block128 ciphertext_{};
  std::uint32_t counter_ = 0;
  aes::Key256 key_{};
  bool start_enc_ff_ = false;
  bool start_dec_ff_ = false;
  bool update_key_ff_ = false;
  bool done_ = true;
  aes::Block128 plaintext_{};
  DecCipherCore dec_;
  CipherCore enc_;
};

}  // namespace aes_dec_top
}  // namespace cbb_sc
