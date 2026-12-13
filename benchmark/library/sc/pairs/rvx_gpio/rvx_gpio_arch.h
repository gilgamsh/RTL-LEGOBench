// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_gpio` (RTL module rvx_gpio).
//
// RTL:      benchmark/library/rtl/rvx_gpio.sv
// Contract: none (the RTL is the contract).
//
// Architecture-level companion: the contract view of a GPIO block is an output
// register with direct/set/clear write masks, an output-enable register, a
// read-only input register, and one-cycle bus responses.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rvx_gpio_params.h"

namespace cbb_sc {
namespace rvx_gpio {

struct GpioRequest {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
  std::uint64_t gpio_input = 0;
};

struct GpioResponse {
  std::uint64_t read_data = 0;
  bool read_response = false;
  bool write_response = false;
  std::uint64_t gpio_oe = 0;
  std::uint64_t gpio_output = 0;
};

inline std::ostream& operator<<(std::ostream& os, const GpioRequest& request) {
  return os << "GpioRequest{addr=" << request.address
            << ",rd=" << request.read_request << ",wr=" << request.write_request
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const GpioResponse& response) {
  return os << "GpioResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",oe=" << response.gpio_oe
            << ",out=" << response.gpio_output << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct GpioContractView {
  struct StepView {
    std::uint64_t oe = 0;
    std::uint64_t out = 0;
    std::uint64_t read_data = 0;
    bool read_response = false;
    bool write_response = false;

    void reset() {
      oe = 0;
      out = 0;
      read_data = 0;
      read_response = false;
      write_response = false;
    }

    GpioResponse step(const GpioRequest& request) {
      if (request.reset) {
        reset();
        return snapshot();
      }
      const std::uint64_t address = request.address & mask_of(P::kAddressWidth);
      const std::uint64_t reg = P::reg_address(address);
      const bool aligned = P::aligned(address);
      const std::uint64_t data = request.write_data & P::kGpioMask;
      if (request.write_request && aligned && P::word_strobe(request.write_strobe)) {
        switch (reg) {
          case P::kRegOe: oe = data; break;
          case P::kRegOut: out = data; break;
          case P::kRegClr: out = out & ~data & P::kGpioMask; break;
          case P::kRegSet: out = out | data; break;
          default: break;
        }
      }
      if (request.read_request && aligned) {
        switch (reg) {
          case P::kRegIn: read_data = request.gpio_input & P::kGpioMask; break;
          case P::kRegOe: read_data = oe & P::kGpioMask; break;
          case P::kRegOut: read_data = out & P::kGpioMask; break;
          case P::kRegClr:
          case P::kRegSet: read_data = 0; break;
          default: break;  // unmapped: the RTL holds the previous value
        }
      }
      read_response = request.read_request;
      write_response = request.write_request;
      return snapshot();
    }

    GpioResponse snapshot() const {
      GpioResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      rsp.gpio_oe = oe & P::kGpioMask;
      rsp.gpio_output = out & P::kGpioMask;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxGpioArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<GpioRequest> req{"req"};
  sc_core::sc_fifo_out<GpioResponse> rsp{"rsp"};

  static constexpr int kResponseLatency = 1;

  SC_HAS_PROCESS(RvxGpioArch);
  explicit RvxGpioArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename GpioContractView<P>::StepView view;
    while (true) {
      const GpioRequest request = req.read();
      const GpioResponse response = view.step(request);
      wait(kResponseLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_gpio
}  // namespace cbb_sc
