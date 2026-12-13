// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `encoder_data_64b66b`.
//
// RTL:      benchmark/library/rtl/encoder_data_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Architecture-level companion: a data-path 64b/66b encoder. An all-zero
// control word marks a data cycle (sync header 01, payload passed through);
// any other control word marks a control cycle (sync header 10, payload
// zeroed). One register of latency on all three fields.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "encoder_data_64b66b_params.h"

namespace cbb_sc {
namespace encoder_data_64b66b {

struct EncodeRequest {
  bool rst = false;             // synchronous active-high reset
  std::uint64_t data = 0;
  std::uint64_t control = 0;
};

// The 66-bit line is carried as its two fields: 66 bits do not fit in the
// 64-bit stimulus word the pair convention uses, and shifting a 64-bit value by
// 64 is undefined behaviour.
struct EncodeResponse {
  std::uint64_t sync_word = 0;
  std::uint64_t encoded_data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const EncodeRequest& request) {
  return os << "EncodeRequest{rst=" << request.rst << ",data=0x" << std::hex << request.data << ",control=0x"
            << request.control << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const EncodeResponse& response) {
  return os << "EncodeResponse{sync=" << response.sync_word << ",data=0x" << std::hex
            << response.encoded_data << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct EncoderDataContractView {
  std::uint64_t sync_word = 0;
  std::uint64_t encoded_data = 0;

  EncodeResponse apply(const EncodeRequest& request) {
    if (request.rst) {
      sync_word = 0;
      encoded_data = 0;
      EncodeResponse cleared;
      cleared.sync_word = 0;
      cleared.encoded_data = 0;
      return cleared;
    }
    const std::uint64_t control = request.control & P::kControlMask;
    if (control == 0) {
      sync_word = P::kDataSync;
      encoded_data = request.data & P::kDataMask;
    } else {
      sync_word = P::kControlSync;
      encoded_data = 0;
    }
    EncodeResponse response;
    response.sync_word = sync_word;
    response.encoded_data = encoded_data;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EncoderDataArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<EncodeRequest> req{"req"};
  sc_core::sc_fifo_out<EncodeResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(EncoderDataArch);
  explicit EncoderDataArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    EncoderDataContractView<P> view;
    while (true) {
      const EncodeResponse response = view.apply(req.read());
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace encoder_data_64b66b
}  // namespace cbb_sc
