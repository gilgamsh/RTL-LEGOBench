// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `S8`.
//
// RTL:      benchmark/library/rtl/S8.sv
// Contract: none in benchmark/library/contracts; the RTL table is the contract.
//
// Architecture-level companion: the module is purely combinational, so the
// architectural view is the lookup table itself, exposed with no timing.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "S8_params.h"

namespace cbb_sc {
namespace S8 {

struct LookupRequest {
  std::uint64_t i_data = 0;
};

struct LookupResponse {
  std::uint64_t o_data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const LookupRequest& request) {
  return os << "LookupRequest{i_data=" << request.i_data << "}";
}

inline std::ostream& operator<<(std::ostream& os, const LookupResponse& response) {
  return os << "LookupResponse{o_data=" << response.o_data << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct S8ContractView {
  static constexpr int kLatencyCycles = 0;  // combinational

  static std::uint64_t apply(std::uint64_t i_data) {
    return P::lookup(i_data);
  }
};

// SC wrapper: combinational, re-evaluated whenever the input changes.
template <typename P = Params>
class S8Arch : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(S8Arch);
  explicit S8Arch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data;
  }

 private:
  void eval() { o_data.write(P::lookup(i_data.read())); }
};

}  // namespace S8
}  // namespace cbb_sc
