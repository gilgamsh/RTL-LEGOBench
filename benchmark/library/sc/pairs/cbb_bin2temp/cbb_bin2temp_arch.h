// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_bin2temp_params.h"
#include <array>
namespace cbb_sc::cbb_bin2temp {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  y[0] = (uint64_t(1) << x[0]) - 1;
  return y;
}

} // namespace cbb_sc::cbb_bin2temp
