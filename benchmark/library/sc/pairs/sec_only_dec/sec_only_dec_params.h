// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
namespace cbb_sc::sec_only_dec {
inline constexpr int DW=32, CW=6;
static_assert(DW==32 && CW==6, "This companion validates DW=32 only; regenerate and verify matrices for other widths.");
inline constexpr std::array<unsigned,DW> columns = {3, 5, 6, 9, 10, 12, 17, 18, 20, 24, 33, 34, 36, 40, 48, 7, 56, 11, 52, 13, 50, 14, 49, 19, 44, 21, 42, 22, 41, 25, 38, 26};
inline constexpr std::array<std::uint32_t,CW> rows = {0x32ca844bU, 0xccb28895U, 0x4b2c9126U, 0xb52b2238U, 0xaad543c0U, 0x55557c00U};
}
