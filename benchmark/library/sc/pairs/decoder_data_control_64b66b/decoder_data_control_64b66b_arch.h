// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `decoder_data_control_64b66b`.
//
// RTL:      benchmark/library/rtl/decoder_data_control_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Architecture-level companion: the contract view of a 64b/66b receive path.
// One transaction carries one 66-bit line; the response is the decoded word,
// the decoded control word, and the two error flags. While `valid` is low the
// RTL holds every output, which the cycle model reproduces; the contract view
// simply reports the decode of the presented line.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "decoder_data_control_64b66b_params.h"

namespace cbb_sc {
namespace decoder_data_control_64b66b {

struct DecodeRequest {
  bool rst = false;          // synchronous active-high reset
  bool valid = false;        // decoder_data_valid_in
  std::uint64_t sync = 0;    // decoder_data_in[65:64]
  std::uint64_t type_field = 0;   // decoder_data_in[63:56]
  std::uint64_t payload = 0;      // decoder_data_in[55:0]
};

struct DecodeResponse {
  std::uint64_t data = 0;
  std::uint64_t control = 0;
  bool sync_error = false;
  bool error = false;
};

inline std::ostream& operator<<(std::ostream& os, const DecodeRequest& request) {
  return os << "DecodeRequest{valid=" << request.valid << ",sync=" << request.sync
            << ",type=0x" << std::hex << request.type_field << ",payload=0x"
            << request.payload << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DecodeResponse& response) {
  return os << "DecodeResponse{data=0x" << std::hex << response.data << ",control=0x"
            << response.control << std::dec << ",sync_error=" << response.sync_error
            << ",error=" << response.error << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct DecoderContractView {
  static DecodeResponse apply(const DecodeRequest& request) {
    DecodeResponse response;
    if (request.rst) {
      return response;
    }
    const std::uint64_t sync = request.sync & P::kSyncMask;
    response.data = data_out_for(sync, request.type_field, request.payload);
    response.control = control_out_for(sync, request.type_field);
    response.sync_error = (sync != P::kDataSync && sync != P::kControlSync);
    const bool type_bad = (sync == P::kControlSync) && !type_field_valid(request.type_field);
    const bool ctrl_bad = wrong_ctrl_for(sync, request.type_field, request.payload);
    response.error = type_bad || ctrl_bad;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DecoderArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DecodeRequest> req{"req"};
  sc_core::sc_fifo_out<DecodeResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(DecoderArch);
  explicit DecoderArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const DecodeResponse response = DecoderContractView<P>::apply(req.read());
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace decoder_data_control_64b66b
}  // namespace cbb_sc
