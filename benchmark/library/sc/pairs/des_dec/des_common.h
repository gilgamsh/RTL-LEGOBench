// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// DES primitives shared by the `des_enc` and `des_dec` companion pairs.
//
// Everything here is derived from the frozen RTL's own permutation tables
// (see des_gen_tables.py); nothing is re-derived from the DES standard, so a
// mismatch between this code and the RTL is a real behavioural difference
// rather than a table transcription error.
//
// Bit convention: the RTL indexes vectors as `[1:N]` with index 1 = MSB.
// `bit1()` converts; all other helpers keep the 1-based convention.
#pragma once

#include <cstdint>

#include "des_tables.h"

namespace cbb_sc {
namespace des {

inline constexpr int kRounds = 16;
inline constexpr int kDataBits = 64;
inline constexpr int kKeyBits = 64;
// Rotations applied by round 1..16 of the key schedule (RTL: `i==1||2||9||16`).
inline constexpr int kKeyShifts[kRounds] = {1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1};

// Bit `index` (1 = MSB) of a `width`-bit vector.
inline bool bit1(std::uint64_t value, int index, int width) {
  return ((value >> (width - index)) & 1u) != 0;
}

inline std::uint64_t permute(std::uint64_t src, const int* table, int out_bits,
                             int src_bits) {
  std::uint64_t out = 0;
  for (int i = 0; i < out_bits; ++i) {
    out = (out << 1) | (bit1(src, table[i], src_bits) ? 1u : 0u);
  }
  return out;
}

inline std::uint32_t rotl28(std::uint32_t value, int amount) {
  value &= 0x0FFFFFFFu;
  return ((value << amount) | (value >> (28 - amount))) & 0x0FFFFFFFu;
}

inline std::uint32_t rotr28(std::uint32_t value, int amount) {
  return rotl28(value, (28 - amount) % 28);
}

// f(R, K): expansion E, key XOR, eight S-boxes, P permutation.
inline std::uint32_t round_f(std::uint32_t r32, std::uint64_t k48) {
  const std::uint64_t mixed = permute(r32, kE, 48, 32) ^ (k48 & 0xFFFFFFFFFFFFull);
  std::uint32_t s_out = 0;
  for (int box = 0; box < 8; ++box) {
    // Bits [6*box+1 .. 6*box+6] of the 48-bit value, first bit = MSB.
    const int index = static_cast<int>((mixed >> (48 - 6 * (box + 1))) & 0x3Fu);
    s_out = (s_out << 4) | kSBox[box][index];
  }
  return static_cast<std::uint32_t>(permute(s_out, kP, 32, 32));
}

// PC1 + rotations. c[i]/d[i] are the key halves *after* i rotations, which is
// what the RTL feeds into PC2 for round i (`perm_ch = {C_nx, D_nx}`).
inline void key_schedule(std::uint64_t key, std::uint32_t c[kRounds + 1],
                         std::uint32_t d[kRounds + 1]) {
  c[0] = static_cast<std::uint32_t>(permute(key, kPC1C, 28, 64));
  d[0] = static_cast<std::uint32_t>(permute(key, kPC1D, 28, 64));
  for (int i = 1; i <= kRounds; ++i) {
    c[i] = rotl28(c[i - 1], kKeyShifts[i - 1]);
    d[i] = rotl28(d[i - 1], kKeyShifts[i - 1]);
  }
}

inline std::uint64_t round_key(std::uint32_t c, std::uint32_t d) {
  return permute((static_cast<std::uint64_t>(c) << 28) | d, kPC2, 48, 56);
}

// Architectural DES. `decrypt` walks the key schedule backwards; the IP/FP and
// the round function are shared with encryption, exactly as in the RTL.
inline std::uint64_t block(std::uint64_t data, std::uint64_t key, bool decrypt) {
  std::uint32_t c[kRounds + 1];
  std::uint32_t d[kRounds + 1];
  key_schedule(key, c, d);

  const std::uint64_t ip = permute(data, kIP, 64, 64);
  std::uint32_t l = static_cast<std::uint32_t>(ip >> 32);
  std::uint32_t r = static_cast<std::uint32_t>(ip & 0xFFFFFFFFu);
  for (int i = 1; i <= kRounds; ++i) {
    const int round = decrypt ? (kRounds + 1 - i) : i;
    const std::uint32_t next_r = l ^ round_f(r, round_key(c[round], d[round]));
    l = r;
    r = next_r;
  }
  return permute((static_cast<std::uint64_t>(r) << 32) | l, kFP, 64, 64);
}

// FIPS 46-3 / SP 800-17 known-answer vector, used as an independent oracle by
// both DES testbenches.
inline constexpr std::uint64_t kKatPlaintext = 0x0123456789ABCDEFull;
inline constexpr std::uint64_t kKatKey = 0x133457799BBCDFF1ull;
inline constexpr std::uint64_t kKatCiphertext = 0x85E813540F0AB405ull;

}  // namespace des
}  // namespace cbb_sc
