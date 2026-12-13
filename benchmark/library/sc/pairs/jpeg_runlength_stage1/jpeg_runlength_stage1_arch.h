// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `jpeg_runlength_stage1`.
//
// RTL:      benchmark/library/rtl/jpeg_runlength_stage1.sv
// Contract: benchmark/library/contracts/jpeg_runlength_enc_0001.json
//
// Architecture-level companion: the contract view of the run-length encoder
// front end. One architectural transaction is one coefficient; the symbol
// stream is the DC symbol on go_in, (run, size, amplitude) for non-zero
// coefficients, ZRL for sixteen zeros and EOB for a partial trailing run.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "jpeg_runlength_stage1_params.h"

namespace cbb_sc {
namespace jpeg_runlength_stage1 {

struct Stage1Request {
  bool go = false;
  std::uint64_t din = 0;
};

struct Stage1Response {
  std::uint64_t rlen = 0;
  std::uint64_t size = 0;
  std::uint64_t amp = 0;
  bool den = false;
  bool dcterm = false;
};

inline std::ostream& operator<<(std::ostream& os, const Stage1Request& request) {
  return os << "Stage1Request{go=" << request.go << ",din=" << request.din << "}";
}

inline std::ostream& operator<<(std::ostream& os, const Stage1Response& response) {
  return os << "Stage1Response{rlen=" << response.rlen << ",size=" << response.size
            << ",amp=" << response.amp << ",den=" << response.den
            << ",dcterm=" << response.dcterm << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct Stage1ContractView {
  struct StepView {
    std::uint64_t block_pos = 0;
    std::uint64_t zero_run = 0;
    Stage1Response out;

    void reset() {
      block_pos = 0;
      zero_run = 0;
      out = Stage1Response{};
    }

    Stage1Response step(bool rst, bool enable, bool go, std::uint64_t din_raw) {
      if (rst) {
        reset();
        return out;
      }
      if (!enable) {
        return out;  // frozen
      }
      const std::uint64_t din = din_raw & P::kCoeffMask;
      std::uint64_t n_block = block_pos, n_zero = zero_run;
      Stage1Response n_out;  // the RTL clears every output symbol first
      if (go) {
        n_block = 0;
        n_zero = 0;
        n_out.size = static_cast<std::uint64_t>(P::coefficient_size(din));
        n_out.amp = din;
        n_out.den = true;
        n_out.dcterm = true;
      } else {
        if (block_pos != P::kLastBlockPos) n_block = block_pos + 1;
        if (din == 0) {
          if (zero_run == P::kZrlZeroRun) {
            n_out.rlen = P::kZrlZeroRun;  // ZRL
            n_zero = 0;
            n_out.den = true;
          } else if (block_pos == P::kEobBlockPos) {
            n_zero = 0;  // EOB
            n_out.den = true;
          } else {
            n_zero = zero_run + 1;
          }
        } else {
          n_out.rlen = zero_run;
          n_out.size = static_cast<std::uint64_t>(P::coefficient_size(din));
          n_out.amp = din;
          n_zero = 0;
          n_out.den = true;
        }
      }
      block_pos = n_block & P::kBlockPosMask;
      zero_run = n_zero & P::kSymbolMask;
      out = n_out;
      return out;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class JpegRunlengthStage1Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Stage1Request> req{"req"};
  sc_core::sc_fifo_out<Stage1Response> rsp{"rsp"};

  SC_HAS_PROCESS(JpegRunlengthStage1Arch);
  explicit JpegRunlengthStage1Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename Stage1ContractView<P>::StepView view;
    while (true) {
      const Stage1Request request = req.read();
      const Stage1Response response =
          view.step(false, true, request.go, request.din);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace jpeg_runlength_stage1
}  // namespace cbb_sc
