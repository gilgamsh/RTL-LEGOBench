#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cos_sin_map {
struct Parameters {
  static constexpr int PHS_DW = 6;
  static constexpr int NEG_SIN = 0;
};
static_assert(Parameters::PHS_DW == 6, "Regenerate this fixed companion before changing PHS_DW");
static_assert(Parameters::NEG_SIN == 0, "Regenerate this fixed companion before changing NEG_SIN");
}
