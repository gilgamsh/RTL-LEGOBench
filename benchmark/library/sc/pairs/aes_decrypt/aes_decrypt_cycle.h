// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `aes_decrypt`.
//
// RTL: benchmark/library/rtl/aes_decrypt.sv
//
// Cycle-accurate companion. Unlike `aes_encrypt`, this RTL does not inline its
// key expander: it instantiates `aes_ke`, so this model carries a second,
// independent 1920-bit register and its 15-bit step counter. Three RTL
// properties are modelled literally:
//
//   * the sub-instance's i_start is `i_start & i_update_key`, so a key load
//     needs both signals high on the same edge;
//   * round_ff sits at 0 (holding the loaded block) until the sub-instance
//     raises key_done, then counts 1..15;
//   * round key r is read as `15 - round_ff`, i.e. the keys are applied in
//     reverse order, and MixColumns is skipped on the first round only.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_decrypt_params.h"

namespace cbb_sc {
namespace aes_decrypt {

template <typename P = Params>
class AesDecryptCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_update_key{"i_update_key"};
  sc_core::sc_in<aes::Key256> i_key{"i_key"};
  sc_core::sc_in<bool> i_start{"i_start"};
  sc_core::sc_in<aes::Block128> i_data{"i_data"};
  sc_core::sc_out<bool> o_done{"o_done"};
  sc_core::sc_out<aes::Block128> o_data{"o_data"};

  SC_HAS_PROCESS(AesDecryptCycle);
  explicit AesDecryptCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  using State = std::array<std::array<std::uint8_t, 4>, 4>;  // [row][column]
  static constexpr int kWords = aes::kWords256;
  static constexpr int kLastRound = P::kRoundCount;  // 15
  static constexpr int kKeyStepsBits = 15;

  static std::uint8_t key_byte(const std::array<std::uint32_t, kWords>& reg, int index,
                               int row) {
    return static_cast<std::uint8_t>(
        reg[static_cast<std::size_t>(index)] >> (8 * (3 - row)));
  }

  void reset() {
    expanded_key_.fill(0);
    for (auto& row : state_) {
      row.fill(0);
    }
    round_ = 0;
    steps_ff_ = 0;
    done_ = false;
  }

  void compute_comb() {
    const bool start = i_start.read();
    const bool update = i_update_key.read();
    const bool key_start = start && update;  // RTL: i_start & i_update_key
    const aes::Key256 key = i_key.read();
    const aes::Block128 data = i_data.read();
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
  }

  void update_regs() {
    const bool start = i_start.read();
    if (start) {
      round_ = i_update_key.read() ? 0 : 1;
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

  void drive_outputs() {
    aes::Block128 out;
    for (int j = 0; j < 4; ++j) {
      std::uint32_t word = 0;
      for (int i = 0; i < 4; ++i) {
        word = (word << 8) |
               state_[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      }
      out.word[static_cast<std::size_t>(j)] = word;
    }
    o_data.write(out);
    o_done.write(done_);
  }

  void eval() {
    if (!rst_async_n.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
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

}  // namespace aes_decrypt
}  // namespace cbb_sc
