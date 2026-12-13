// SPDX-License-Identifier: MIT
#pragma once
#include "arb_sp_params.h"
#include <array>
namespace cbb_sc::arb_sp {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 3>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  y[0] = x[0] != 0;
  y[2] = x[0] & (~x[0] + 1);
  for (unsigned j = 1; j < 4; ++j)
    if (x[0] & ((1u << j) - 1))
      y[1] |= 1u << (j - 1);
  return y;
}

} // namespace cbb_sc::arb_sp
