// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
namespace cbb_sc::spram_wrap {
inline constexpr unsigned DEPTH=8, DATA_BW=32, RDPL_NUM=2;
static_assert(DEPTH==8 && DATA_BW==32 && RDPL_NUM==2, "This companion is specialized to DEPTH=8 DATA_BW=32 RDPL_NUM=2.");
inline constexpr std::array<unsigned,32> only_columns={3, 5, 6, 9, 10, 12, 17, 18, 20, 24, 33, 34, 36, 40, 48, 7, 56, 11, 52, 13, 50, 14, 49, 19, 44, 21, 42, 22, 41, 25, 38, 26};
inline constexpr std::array<unsigned,32> ded_columns={7, 56, 67, 76, 112, 11, 52, 69, 26, 35, 44, 81, 82, 13, 37, 42, 84, 88, 98, 14, 49, 50, 73, 100, 19, 28, 38, 74, 97, 21, 25, 70};
inline constexpr std::array<std::uint32_t,6> only_rows={0x32ca844bU, 0xccb28895U, 0x4b2c9126U, 0xb52b2238U, 0xaad543c0U, 0x55557c00U};
inline constexpr std::array<std::uint32_t,7> ded_rows={0x71506aa5U, 0x8d2c9325U, 0xa68964c9U, 0x4a4aa52aU, 0x63331952U, 0x14b4c652U, 0x98c7189cU};
}
