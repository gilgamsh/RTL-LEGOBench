// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::spi_rw_reg {
constexpr unsigned CMD_LEN = 4;
constexpr unsigned DATA_LEN = 4;
constexpr unsigned RW_POS = 7;
constexpr unsigned CLK_DIV = 4;
constexpr unsigned CPOL = 1;
constexpr unsigned CPHA = 1;
constexpr unsigned TURNROUND = 0;
} // namespace cbb_sc::spi_rw_reg

static_assert(cbb_sc::spi_rw_reg::CMD_LEN == 4,
              "spi_rw_reg: unsupported CMD_LEN; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::spi_rw_reg::DATA_LEN == 4,
              "spi_rw_reg: unsupported DATA_LEN; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::spi_rw_reg::RW_POS == 7,
    "spi_rw_reg: unsupported RW_POS; this companion is a fixed specialization");
static_assert(cbb_sc::spi_rw_reg::CLK_DIV == 4,
              "spi_rw_reg: unsupported CLK_DIV; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::spi_rw_reg::CPOL == 1,
    "spi_rw_reg: unsupported CPOL; this companion is a fixed specialization");
static_assert(
    cbb_sc::spi_rw_reg::CPHA == 1,
    "spi_rw_reg: unsupported CPHA; this companion is a fixed specialization");
static_assert(cbb_sc::spi_rw_reg::TURNROUND == 0,
              "spi_rw_reg: unsupported TURNROUND; this companion is a fixed "
              "specialization");
