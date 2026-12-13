// SPDX-License-Identifier: MIT
#pragma once
namespace cbb_sc::i2c_mst {
constexpr unsigned CLK_DIV=2, LEN_BW=4;
static_assert(CLK_DIV==2 && LEN_BW==4,"Review models and cosim harness before changing fixed parameters");
}
