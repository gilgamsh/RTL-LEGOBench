// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_sp_params.h"
#include <array>
namespace cbb_sc::cbb_arb_sp {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  y[0] = x[0] & (~x[0] + 1);
  return y;
}

} // namespace cbb_sc::cbb_arb_sp
