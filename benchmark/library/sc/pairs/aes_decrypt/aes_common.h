// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// AES-256 key expansion, written from FIPS-197 §5.2 rather than copied from
// the RTL. That is deliberate: it is the independent oracle the `aes_ke` pair
// is checked against, so it must not share the RTL's structure.
//
// Byte order: a 256-bit key is read big-endian, key byte 0 is the most
// significant byte. `w[0..7]` are the key words, `w[8..59]` the expanded ones;
// round key r is `w[4r..4r+3]`.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>
#include <string>

#include "aes_tables.h"

namespace cbb_sc {
namespace aes {

// AES operation modes, shared by the aes_enc_top / aes_dec_top pairs. These
// mirror the RTL localparams ECB/CBC/PCBC/CFB/OFB/CTR.
enum AesMode : std::uint8_t {
  kAesEcb = 0,
  kAesCbc = 1,
  kAesPcbc = 2,
  kAesCfb = 3,
  kAesOfb = 4,
  kAesCtr = 5,
};

inline const char* aes_mode_name(std::uint8_t mode) {
  switch (mode) {
    case kAesEcb: return "ECB";
    case kAesCbc: return "CBC";
    case kAesPcbc: return "PCBC";
    case kAesCfb: return "CFB";
    case kAesOfb: return "OFB";
    case kAesCtr: return "CTR";
    default: return "ECB(default)";
  }
}

inline constexpr int kRounds256 = 14;

// A 256-bit key as eight big-endian words, word 0 most significant.
struct Key256 {
  std::array<std::uint32_t, 8> word{};

  bool operator==(const Key256& other) const { return word == other.word; }
};

// A 128-bit block as four big-endian words, word 0 most significant. Word k
// holds state column k, with row 0 in the most significant byte.
struct Block128 {
  std::array<std::uint32_t, 4> word{};

  bool operator==(const Block128& other) const { return word == other.word; }
};

inline std::ostream& operator<<(std::ostream& os, const Key256& key) {
  os << "Key256{";
  for (int i = 0; i < 8; ++i) {
    os << std::hex << (i ? " " : "") << key.word[static_cast<std::size_t>(i)];
  }
  return os << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const Block128& block) {
  os << "Block128{";
  for (int i = 0; i < 4; ++i) {
    os << std::hex << (i ? " " : "") << block.word[static_cast<std::size_t>(i)];
  }
  return os << std::dec << "}";
}

// sc_signal<T> instantiates sc_trace for T even when tracing is unused.
inline void sc_trace(sc_core::sc_trace_file* tf, const Key256& key,
                     const std::string& name) {
  for (int i = 0; i < 8; ++i) {
    sc_core::sc_trace(tf, key.word[static_cast<std::size_t>(i)],
                      name + "[" + std::to_string(i) + "]");
  }
}

inline void sc_trace(sc_core::sc_trace_file* tf, const Block128& block,
                     const std::string& name) {
  for (int i = 0; i < 4; ++i) {
    sc_core::sc_trace(tf, block.word[static_cast<std::size_t>(i)],
                      name + "[" + std::to_string(i) + "]");
  }
}
inline constexpr int kWords256 = 4 * (kRounds256 + 1);  // 60

inline std::uint32_t sub_word(std::uint32_t word) {
  return (static_cast<std::uint32_t>(kSBox[(word >> 24) & 0xFFu]) << 24) |
         (static_cast<std::uint32_t>(kSBox[(word >> 16) & 0xFFu]) << 16) |
         (static_cast<std::uint32_t>(kSBox[(word >> 8) & 0xFFu]) << 8) |
         static_cast<std::uint32_t>(kSBox[word & 0xFFu]);
}

inline std::uint32_t rot_word(std::uint32_t word) {
  return ((word << 8) | (word >> 24)) & 0xFFFFFFFFu;
}

inline constexpr std::uint8_t kRcon[7] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40};

// One cycle of the RTL's rolling key-expansion wavefront, shared by every
// companion whose RTL embeds a copy of the expander (aes_ke, aes_encrypt,
// aes_decrypt). It reads the whole current 60-word register and produces the 14
// four-word steps the RTL concatenates back into it.
inline void expansion_step(const std::array<std::uint32_t, kWords256>& reg,
                           std::array<std::uint32_t, 4 * kRounds256>& step) {
  for (int i = 0; i < kRounds256; ++i) {
    const std::size_t base = static_cast<std::size_t>(4 * i);
    const std::uint32_t last = reg[static_cast<std::size_t>(7 + 4 * i)];
    std::uint32_t sub = 0;
    if (i % 2 == 0) {
      // RTL: RotWord = {word[23:0], word[31:24]}, then SubWord, then the top
      // byte is XORed with Rcon[i/2].
      const std::uint32_t rot = (last << 8) | (last >> 24);
      sub = sub_word(rot);
      const std::uint32_t top =
          ((sub >> 24) ^ kRcon[static_cast<std::size_t>(i / 2)]) & 0xFFu;
      sub = (sub & 0x00FFFFFFu) | (top << 24);
    } else {
      sub = sub_word(last);
    }
    step[base] = reg[base] ^ sub;
    step[base + 1] = reg[base + 1] ^ step[base];
    step[base + 2] = reg[base + 2] ^ step[base + 1];
    step[base + 3] = reg[base + 3] ^ step[base + 2];
  }
}

// RTL key-expansion register update: keep the top eight words (the key, or the
// new key when i_update_key is high) and append 13 of the 14 steps. The 14th
// step is dropped by the 1920-bit truncation, exactly as in the RTL.
inline std::array<std::uint32_t, kWords256> expansion_register(
    const std::array<std::uint32_t, 8>& key_words,
    const std::array<std::uint32_t, 4 * kRounds256>& step) {
  std::array<std::uint32_t, kWords256> next{};
  for (int i = 0; i < 8; ++i) {
    next[static_cast<std::size_t>(i)] = key_words[static_cast<std::size_t>(i)];
  }
  for (int i = 0; i < kWords256 - 8; ++i) {
    next[static_cast<std::size_t>(8 + i)] = step[static_cast<std::size_t>(i)];
  }
  return next;
}

// The 60-word expanded key for a 256-bit key given as 8 words.
inline std::array<std::uint32_t, kWords256> expand_key_256(
    const std::array<std::uint32_t, 8>& key_words) {
  std::array<std::uint32_t, kWords256> w{};
  for (int i = 0; i < 8; ++i) {
    w[i] = key_words[i];
  }
  for (int i = 8; i < kWords256; ++i) {
    std::uint32_t temp = w[i - 1];
    if (i % 8 == 0) {
      temp = sub_word(rot_word(temp)) ^ (static_cast<std::uint32_t>(kRcon[i / 8 - 1]) << 24);
    } else if (i % 8 == 4) {
      temp = sub_word(temp);
    }
    w[i] = w[i - 8] ^ temp;
  }
  return w;
}

// ---------------------------------------------------------------- AES cipher
// FIPS-197 AES-256 encryption, written from the standard and independent of the
// RTL's structure (the RTL computes ShiftRows/MixColumns over an [i][j] state
// array; this works on column words). Used as the oracle for the aes_encrypt /
// aes_decrypt / aes_enc_top / aes_dec_top pairs.

inline std::uint8_t xtime(std::uint8_t value) {
  const std::uint16_t shifted = static_cast<std::uint16_t>(value) << 1;
  return static_cast<std::uint8_t>(shifted ^ ((shifted & 0x100u) ? 0x1Bu : 0u));
}

// Column j of the state, rows 0..3 packed into one big-endian word.
inline std::uint32_t mix_column(std::uint32_t column) {
  const std::uint8_t a0 = static_cast<std::uint8_t>(column >> 24);
  const std::uint8_t a1 = static_cast<std::uint8_t>(column >> 16);
  const std::uint8_t a2 = static_cast<std::uint8_t>(column >> 8);
  const std::uint8_t a3 = static_cast<std::uint8_t>(column);
  const std::uint8_t b0 = static_cast<std::uint8_t>(xtime(a0) ^ xtime(a1) ^ a1 ^ a2 ^ a3);
  const std::uint8_t b1 = static_cast<std::uint8_t>(a0 ^ xtime(a1) ^ xtime(a2) ^ a2 ^ a3);
  const std::uint8_t b2 = static_cast<std::uint8_t>(a0 ^ a1 ^ xtime(a2) ^ xtime(a3) ^ a3);
  const std::uint8_t b3 = static_cast<std::uint8_t>(xtime(a0) ^ a0 ^ a1 ^ a2 ^ xtime(a3));
  return (static_cast<std::uint32_t>(b0) << 24) | (static_cast<std::uint32_t>(b1) << 16) |
         (static_cast<std::uint32_t>(b2) << 8) | static_cast<std::uint32_t>(b3);
}

inline std::uint32_t sub_bytes_word(std::uint32_t word) { return sub_word(word); }

inline std::uint32_t shift_rows_word(const std::array<std::uint32_t, 4>& column, int j) {
  // Row i comes from column (j + i) mod 4.
  std::uint32_t out = 0;
  for (int i = 0; i < 4; ++i) {
    const std::uint32_t source = column[static_cast<std::size_t>((j + i) % 4)];
    const std::uint8_t byte =
        static_cast<std::uint8_t>(source >> (8 * (3 - i)));
    out |= static_cast<std::uint32_t>(byte) << (8 * (3 - i));
  }
  return out;
}

inline Block128 encrypt_block_256(const Key256& key, const Block128& plain) {
  const std::array<std::uint32_t, kWords256> w = expand_key_256(key.word);
  std::array<std::uint32_t, 4> state = plain.word;
  for (int round = 0; round <= kRounds256; ++round) {
    if (round > 0) {
      std::array<std::uint32_t, 4> subbed{};
      for (int j = 0; j < 4; ++j) {
        subbed[static_cast<std::size_t>(j)] = sub_bytes_word(state[static_cast<std::size_t>(j)]);
      }
      std::array<std::uint32_t, 4> shifted{};
      for (int j = 0; j < 4; ++j) {
        shifted[static_cast<std::size_t>(j)] = shift_rows_word(subbed, j);
      }
      if (round != kRounds256) {
        for (int j = 0; j < 4; ++j) {
          shifted[static_cast<std::size_t>(j)] = mix_column(shifted[static_cast<std::size_t>(j)]);
        }
      }
      state = shifted;
    }
    for (int j = 0; j < 4; ++j) {
      state[static_cast<std::size_t>(j)] ^=
          w[static_cast<std::size_t>(4 * round + j)];
    }
  }
  Block128 out;
  out.word = state;
  return out;
}

inline std::uint8_t gmul(std::uint8_t a, std::uint8_t b) {
  std::uint8_t result = 0;
  for (int i = 0; i < 8; ++i) {
    if (b & 1u) {
      result ^= a;
    }
    const bool high = (a & 0x80u) != 0;
    a = static_cast<std::uint8_t>(a << 1);
    if (high) {
      a ^= 0x1Bu;
    }
    b = static_cast<std::uint8_t>(b >> 1);
  }
  return result;
}

inline std::uint32_t inv_mix_column(std::uint32_t column) {
  const std::uint8_t a0 = static_cast<std::uint8_t>(column >> 24);
  const std::uint8_t a1 = static_cast<std::uint8_t>(column >> 16);
  const std::uint8_t a2 = static_cast<std::uint8_t>(column >> 8);
  const std::uint8_t a3 = static_cast<std::uint8_t>(column);
  const std::uint8_t b0 = static_cast<std::uint8_t>(
      gmul(a0, 0x0E) ^ gmul(a1, 0x0B) ^ gmul(a2, 0x0D) ^ gmul(a3, 0x09));
  const std::uint8_t b1 = static_cast<std::uint8_t>(
      gmul(a0, 0x09) ^ gmul(a1, 0x0E) ^ gmul(a2, 0x0B) ^ gmul(a3, 0x0D));
  const std::uint8_t b2 = static_cast<std::uint8_t>(
      gmul(a0, 0x0D) ^ gmul(a1, 0x09) ^ gmul(a2, 0x0E) ^ gmul(a3, 0x0B));
  const std::uint8_t b3 = static_cast<std::uint8_t>(
      gmul(a0, 0x0B) ^ gmul(a1, 0x0D) ^ gmul(a2, 0x09) ^ gmul(a3, 0x0E));
  return (static_cast<std::uint32_t>(b0) << 24) | (static_cast<std::uint32_t>(b1) << 16) |
         (static_cast<std::uint32_t>(b2) << 8) | static_cast<std::uint32_t>(b3);
}

// Row i of the state after the inverse row shift: it comes from column
// (j - i) mod 4 of the input.
inline std::uint32_t inv_shift_rows_word(const std::array<std::uint32_t, 4>& column, int j) {
  std::uint32_t out = 0;
  for (int i = 0; i < 4; ++i) {
    const std::uint32_t source = column[static_cast<std::size_t>(((j - i) % 4 + 4) % 4)];
    const std::uint8_t byte = static_cast<std::uint8_t>(source >> (8 * (3 - i)));
    out |= static_cast<std::uint32_t>(byte) << (8 * (3 - i));
  }
  return out;
}

inline std::uint32_t inv_sub_bytes_word(std::uint32_t word) {
  return (static_cast<std::uint32_t>(kInvSBox[(word >> 24) & 0xFFu]) << 24) |
         (static_cast<std::uint32_t>(kInvSBox[(word >> 16) & 0xFFu]) << 16) |
         (static_cast<std::uint32_t>(kInvSBox[(word >> 8) & 0xFFu]) << 8) |
         static_cast<std::uint32_t>(kInvSBox[word & 0xFFu]);
}

// FIPS-197 §5.3 inverse cipher (the straightforward form, not the equivalent
// one): round keys are applied in reverse order and MixColumns is inverted.
inline Block128 decrypt_block_256(const Key256& key, const Block128& cipher) {
  const std::array<std::uint32_t, kWords256> w = expand_key_256(key.word);
  std::array<std::uint32_t, 4> state = cipher.word;
  for (int j = 0; j < 4; ++j) {
    state[static_cast<std::size_t>(j)] ^= w[static_cast<std::size_t>(4 * kRounds256 + j)];
  }
  for (int round = kRounds256 - 1; round >= 0; --round) {
    std::array<std::uint32_t, 4> shifted{};
    for (int j = 0; j < 4; ++j) {
      shifted[static_cast<std::size_t>(j)] = inv_shift_rows_word(state, j);
    }
    std::array<std::uint32_t, 4> subbed{};
    for (int j = 0; j < 4; ++j) {
      subbed[static_cast<std::size_t>(j)] = inv_sub_bytes_word(shifted[static_cast<std::size_t>(j)]);
    }
    for (int j = 0; j < 4; ++j) {
      subbed[static_cast<std::size_t>(j)] ^= w[static_cast<std::size_t>(4 * round + j)];
    }
    if (round > 0) {
      for (int j = 0; j < 4; ++j) {
        subbed[static_cast<std::size_t>(j)] = inv_mix_column(subbed[static_cast<std::size_t>(j)]);
      }
    }
    state = subbed;
  }
  Block128 out;
  out.word = state;
  return out;
}

inline Block128 xor_block(const Block128& a, const Block128& b) {
  Block128 out;
  for (int i = 0; i < 4; ++i) {
    out.word[static_cast<std::size_t>(i)] =
        a.word[static_cast<std::size_t>(i)] ^ b.word[static_cast<std::size_t>(i)];
  }
  return out;
}

// RTL CTR input block: {counter[31:16], iv[111:16], counter[15:0]}.
inline Block128 ctr_block(const Block128& iv, std::uint32_t counter) {
  Block128 out;
  out.word[0] = (counter & 0xFFFF0000u) | (iv.word[0] & 0x0000FFFFu);
  out.word[1] = iv.word[1];
  out.word[2] = iv.word[2];
  out.word[3] = (iv.word[3] & 0xFFFF0000u) | (counter & 0x0000FFFFu);
  return out;
}

// FIPS-197 Appendix C.3 known-answer vector.
inline constexpr std::array<std::uint32_t, 8> kKatKey256 = {
    0x00010203, 0x04050607, 0x08090A0B, 0x0C0D0E0F,
    0x10111213, 0x14151617, 0x18191A1B, 0x1C1D1E1F};
inline constexpr std::array<std::uint32_t, 4> kKatPlaintext128 = {
    0x00112233, 0x44556677, 0x8899AABB, 0xCCDDEEFF};
inline constexpr std::array<std::uint32_t, 4> kKatCiphertext128 = {
    0x8EA2B7CA, 0x516745BF, 0xEAFC4990, 0x4B496089};

}  // namespace aes
}  // namespace cbb_sc
