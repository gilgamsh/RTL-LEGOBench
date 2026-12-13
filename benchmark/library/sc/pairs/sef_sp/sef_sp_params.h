// SPDX-License-Identifier: MIT
#pragma once
namespace cbb_sc::sef_sp {
constexpr unsigned DEPTH=5,DATA_BW=8,RDPL_NUM=2,ADDR_BW=3;
static_assert(DEPTH==5&&DATA_BW==8&&RDPL_NUM==2&&ADDR_BW==3,"Review both models and RTL harness before parameter changes");
}
