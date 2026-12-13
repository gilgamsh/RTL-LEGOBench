// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `aes_encrypt`.
//
// RTL: benchmark/library/rtl/aes_encrypt.sv
//
// Cycle-accurate companion. It mirrors the RTL register for register: the
// 1920-bit key-expansion register, the [i][j] byte state, the round counter and
// the registered o_done. Three RTL properties are modelled literally:
//
//   * the key expander is the same rolling wavefront as `aes_ke`, so it needs
//     `kKeyExpandCycles` edges before the round keys are usable;
//   * the round counter only advances from `i_start` or while `0 < round_ff <
//     14`, so it self-clears after the final round;
//   * when `i_start` and `i_update_key` are both high the round-0 key comes from
//     `i_key` directly, otherwise from the expansion register.
//
// Register-transfer convention, as in every companion pair:
//   compute_comb() -> update_regs() -> drive_outputs(), one call per posedge,
//   with plain member variables as the registers.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"
#include "aes_encrypt_params.h"

namespace cbb_sc {
namespace aes_encrypt {

template <typename P = Params>
class AesEncryptCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_update_key{"i_update_key"};
  sc_core::sc_in<aes::Key256> i_key{"i_key"};
  sc_core::sc_in<bool> i_start{"i_start"};
  sc_core::sc_in<aes::Block128> i_data{"i_data"};
  sc_core::sc_out<bool> o_done{"o_done"};
  sc_core::sc_out<aes::Block128> o_data{"o_data"};

  SC_HAS_PROCESS(AesEncryptCycle);
  explicit AesEncryptCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  using State = std::array<std::array<std::uint8_t, 4>, 4>;  // [row][column]
  static constexpr int kWords = aes::kWords256;
  static constexpr int kRounds = P::kRounds;

  // Byte `row` (0 = most significant) of expanded-key word `index`.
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
    done_ = false;
  }

  // RTL: SubBytes -> ShiftRows -> (MixColumns unless the last round).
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

    if (round_ == static_cast<std::uint8_t>(kRounds)) {
      return shifted;  // last round skips MixColumns
    }
    State mixed{};
    for (int i = 0; i < 4; ++i) {
      const std::uint8_t a0 = shifted[0][static_cast<std::size_t>(i)];
      const std::uint8_t a1 = shifted[1][static_cast<std::size_t>(i)];
      const std::uint8_t a2 = shifted[2][static_cast<std::size_t>(i)];
      const std::uint8_t a3 = shifted[3][static_cast<std::size_t>(i)];
      mixed[0][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::xtime(a0) ^ aes::xtime(a1) ^ a1 ^ a2 ^ a3);
      mixed[1][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          a0 ^ aes::xtime(a1) ^ aes::xtime(a2) ^ a2 ^ a3);
      mixed[2][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          a0 ^ a1 ^ aes::xtime(a2) ^ aes::xtime(a3) ^ a3);
      mixed[3][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
          aes::xtime(a0) ^ a0 ^ a1 ^ a2 ^ aes::xtime(a3));
    }
    return mixed;
  }

  void compute_comb() {
    const bool start = i_start.read();
    const bool update = i_update_key.read();
    const aes::Key256 key = i_key.read();
    const aes::Block128 data = i_data.read();

    // valid_key: the new key while updating, otherwise the register's top words.
    std::array<std::uint32_t, 8> valid_key{};
    for (int i = 0; i < 8; ++i) {
      valid_key[static_cast<std::size_t>(i)] =
          update ? key.word[static_cast<std::size_t>(i)]
                 : expanded_key_[static_cast<std::size_t>(i)];
    }
    std::array<std::uint32_t, 4 * kRounds> step{};
    aes::expansion_step(expanded_key_, step);
    expanded_key_nx_ = aes::expansion_register(valid_key, step);

    State cipher = cipher_step(state_);
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        const std::size_t ui = static_cast<std::size_t>(i);
        const std::size_t uj = static_cast<std::size_t>(j);
        const std::uint8_t in_byte =
            static_cast<std::uint8_t>(data.word[uj] >> (8 * (3 - i)));
        if (start) {
          const std::uint8_t round0_key =
              update ? static_cast<std::uint8_t>(key.word[uj] >> (8 * (3 - i)))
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
    done_nx_ = (round_ == static_cast<std::uint8_t>(kRounds));
  }

  void update_regs() {
    const bool start = i_start.read();
    if (start || (round_ > 0 && round_ < static_cast<std::uint8_t>(kRounds))) {
      round_ = static_cast<std::uint8_t>(round_ + 1);
    } else {
      round_ = 0;
    }
    state_ = state_nx_;
    expanded_key_ = expanded_key_nx_;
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
  State state_{};
  State state_nx_{};
  std::uint8_t round_ = 0;
  bool done_ = false;
  bool done_nx_ = false;
};

}  // namespace aes_encrypt
}  // namespace cbb_sc
