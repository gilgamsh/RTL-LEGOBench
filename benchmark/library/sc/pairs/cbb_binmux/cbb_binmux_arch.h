// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_binmux_params.h"
#include <array>
namespace cbb_sc::cbb_binmux {
using Input = std::array<uint64_t, 2>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  unsigned s = x[0] & 3;
  y[0] = s < 3 ? (x[1] >> (s * 2)) & 3 : 0;
  return y;
}

} // namespace cbb_sc::cbb_binmux
