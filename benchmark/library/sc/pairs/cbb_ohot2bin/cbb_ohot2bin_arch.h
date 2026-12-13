// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_ohot2bin_params.h"
#include <array>
namespace cbb_sc::cbb_ohot2bin {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  auto v = x[0];
  while (v >> 1) {
    v >>= 1;
    ++y[0];
  }
  return y;
}

} // namespace cbb_sc::cbb_ohot2bin
