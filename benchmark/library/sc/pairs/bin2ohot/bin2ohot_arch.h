// SPDX-License-Identifier: MIT
#pragma once
#include "bin2ohot_params.h"
#include <array>
namespace cbb_sc::bin2ohot {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Untimed functional contract; no RTL or cycle-model calls.
inline Output architecture(const Input &x) {
  Output y{};
  y[0] = uint64_t(1) << x[0];
  return y;
}

} // namespace cbb_sc::bin2ohot
