// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `swizzler`.
//
// RTL:      benchmark/library/rtl/swizzler.sv
// Contract: benchmark/library/contracts/swizzler_0005.json
//
// Architecture-level companion. It exposes only the contract surface
// (parameters, packing, latency, error alignment) and resolves one swizzle
// operation per transaction. It deliberately does not model the pipeline
// registers; that is M_P's job.
//
// Note for the pair index: `swizzler` is a pure datapath leaf, so M_A and M_P
// compute the same function and differ only in latency annotation. The two
// layers diverge for modules with internal state or protocol (FIFO, arbiter,
// scheduler); that divergence is where the architecture-level check pays off.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "swizzler_params.h"

namespace cbb_sc {
namespace swizzler {

struct SwizzleRequest {
  bool bypass = false;
  std::uint64_t data_in = 0;
  std::uint64_t swizzle_map_flat = 0;
  std::uint64_t operation_mode = 0;
};

struct SwizzleResponse {
  std::uint64_t data_out = 0;
  bool parity_error = false;
  bool invalid_mapping_error = false;
};

inline std::ostream& operator<<(std::ostream& os, const SwizzleRequest& request) {
  return os << "SwizzleRequest{bypass=" << request.bypass
            << ",data_in=0x" << std::hex << request.data_in
            << ",map=0x" << request.swizzle_map_flat << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SwizzleResponse& response) {
  return os << "SwizzleResponse{data_out=0x" << std::hex << response.data_out
            << std::dec << ",parity_error=" << response.parity_error
            << ",invalid_mapping_error=" << response.invalid_mapping_error << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SwizzlerContractView {
  static SwizzleResponse apply(const SwizzleRequest& request) {
    SwizzleResponse response;
    bool invalid = false;
    std::uint64_t packed = 0;
    for (int g = 0; g < P::kNumLanes; ++g) {
      const std::uint64_t map =
          (request.swizzle_map_flat >> (P::kSwizzleMapWidth * g)) & P::kMapMask;
      invalid = invalid || (map >= P::kNumLanes);
      const int index = static_cast<int>(map & P::kIndexMask);
      const int source_lane = request.bypass ? g : index;
      const std::uint64_t lane =
          (request.data_in >> (P::kDataWidth * source_lane)) & P::kLaneMask;
      // Lane 0 is least-significant; the RTL bit-reverses each output lane.
      packed |= reverse_bits(lane, P::kDataWidth) << (P::kDataWidth * g);
    }
    response.data_out = packed;
    response.invalid_mapping_error = invalid;
    if (P::kEnableParityCheck) {
      // RTL: parity_error = |{ ^lane_i }, i.e. OR of per-lane bit parity.
      bool parity = false;
      for (int p = 0; p < P::kNumLanes; ++p) {
        const std::uint64_t lane =
            (packed >> (P::kDataWidth * p)) & P::kLaneMask;
        bool lane_parity = false;
        for (int b = 0; b < P::kDataWidth; ++b) {
          lane_parity ^= ((lane >> b) & 1u) != 0;
        }
        parity = parity || lane_parity;
      }
      response.parity_error = parity;
    }
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class SwizzlerArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SwizzleRequest> req{"req"};
  sc_core::sc_fifo_out<SwizzleResponse> rsp{"rsp"};

  // Contract-declared latency consumed by the architecture planner.
  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(SwizzlerArch);
  explicit SwizzlerArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const SwizzleRequest request = req.read();
      const SwizzleResponse response =
          SwizzlerContractView<P>::apply(request);
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace swizzler
}  // namespace cbb_sc
