// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `encoder_control_64b66b`.
//
// RTL:      benchmark/library/rtl/encoder_control_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Architecture-level companion: a control-path 64b/66b encoder. Every
// non-reset cycle emits sync header 10; the 8-bit type field and the 56-bit
// payload come from the RTL's lookup table keyed on the 8-bit control word.
// One register of latency on all three fields.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "encoder_control_64b66b_params.h"

namespace cbb_sc {
namespace encoder_control_64b66b {

struct ControlEncodeRequest {
  bool rst = false;             // synchronous active-high reset
  std::uint64_t data = 0;
  std::uint64_t control = 0;
};

struct ControlEncodeResponse {
  std::uint64_t sync_word = 0;
  std::uint64_t type_field = 0;
  std::uint64_t ctrl_words = 0;
};

inline std::ostream& operator<<(std::ostream& os, const ControlEncodeRequest& request) {
  return os << "ControlEncodeRequest{rst=" << request.rst << ",data=0x" << std::hex
            << request.data << ",control=0x" << request.control << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ControlEncodeResponse& response) {
  return os << "ControlEncodeResponse{sync=" << response.sync_word << ",type=0x"
            << std::hex << response.type_field << ",words=0x" << response.ctrl_words
            << std::dec << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct EncoderControlContractView {
  std::uint64_t sync_word = 0;
  std::uint64_t type_field = 0;
  std::uint64_t ctrl_words = 0;

  ControlEncodeResponse apply(const ControlEncodeRequest& request) {
    if (request.rst) {
      sync_word = 0;
      type_field = 0;
      ctrl_words = 0;
      return snapshot();
    }
    sync_word = P::kControlSync;
    type_field = type_field_for(request.data, request.control) & P::kTypeMask;
    ctrl_words = ctrl_words_for(request.data, request.control) & P::kWordsMask;
    return snapshot();
  }

 private:
  ControlEncodeResponse snapshot() const {
    ControlEncodeResponse response;
    response.sync_word = sync_word;
    response.type_field = type_field;
    response.ctrl_words = ctrl_words;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EncoderControlArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<ControlEncodeRequest> req{"req"};
  sc_core::sc_fifo_out<ControlEncodeResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(EncoderControlArch);
  explicit EncoderControlArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    EncoderControlContractView<P> view;
    while (true) {
      const ControlEncodeResponse response = view.apply(req.read());
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace encoder_control_64b66b
}  // namespace cbb_sc
