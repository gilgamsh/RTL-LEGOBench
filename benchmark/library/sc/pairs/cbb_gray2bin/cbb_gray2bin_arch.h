// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_gray2bin_params.h"
#include <array>
namespace cbb_sc::cbb_gray2bin {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  for (auto v = x[0]; v; v >>= 1)
    y[0] ^= v;
  return y;
}

} // namespace cbb_sc::cbb_gray2bin
