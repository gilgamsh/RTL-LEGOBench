// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `shift_register`.
//
// RTL:      benchmark/library/rtl/shift_register.sv
// Contract: none.
//
// Architecture-level view: a TAPS-deep sample delay line that only advances on
// a cycle with load asserted, plus a one-cycle data_out_val pulse. Tap 0 holds
// the newest sample and the packed word puts tap 0 in the least-significant
// lane, matching the RTL's `data_out[j] = reg_array[j]`.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "shift_register_params.h"

namespace cbb_sc {
namespace shift_register {

struct ShiftRequest {
  bool load = false;
  std::uint64_t new_sample = 0;
};

struct ShiftResponse {
  std::uint64_t data_out_packed = 0;
  bool data_out_val = false;
};

inline std::ostream& operator<<(std::ostream& os, const ShiftRequest& request) {
  return os << "ShiftRequest{load=" << request.load << ",new_sample=0x" << std::hex
            << request.new_sample << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ShiftResponse& response) {
  return os << "ShiftResponse{data_out=0x" << std::hex << response.data_out_packed
            << std::dec << ",val=" << response.data_out_val << "}";
}

template <typename P = Params>
inline std::uint64_t pack_taps(const std::array<std::uint64_t, P::kTaps>& taps) {
  std::uint64_t packed = 0;
  for (int j = 0; j < P::kTaps; ++j) {
    packed |= (taps[static_cast<std::size_t>(j)] & P::kDataMask)
              << (P::kDataWidth * j);
  }
  return packed;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct ShiftRegisterContractView {
  std::array<std::uint64_t, P::kTaps> taps{};

  ShiftResponse apply(const ShiftRequest& request) {
    if (request.load) {
      for (int i = P::kTaps - 1; i > 0; --i) {
        taps[static_cast<std::size_t>(i)] = taps[static_cast<std::size_t>(i - 1)];
      }
      taps[0] = request.new_sample & P::kDataMask;
    }
    ShiftResponse response;
    response.data_out_packed = pack_taps<P>(taps);
    response.data_out_val = request.load;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ShiftRegisterArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<ShiftRequest> req{"req"};
  sc_core::sc_fifo_out<ShiftResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(ShiftRegisterArch);
  explicit ShiftRegisterArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    ShiftRegisterContractView<P> view;
    while (true) {
      const ShiftRequest request = req.read();
      rsp.write(view.apply(request));
    }
  }
};

}  // namespace shift_register
}  // namespace cbb_sc
