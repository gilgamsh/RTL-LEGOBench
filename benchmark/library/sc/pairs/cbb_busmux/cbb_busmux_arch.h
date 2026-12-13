// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_busmux_params.h"
#include <array>
namespace cbb_sc::cbb_busmux {
using Input = std::array<uint64_t, 2>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  for (unsigned j = 0; j < 3; ++j)
    if ((x[0] >> j) & 1)
      y[0] |= (x[1] >> (2 * j)) & 3;
  return y;
}

} // namespace cbb_sc::cbb_busmux
