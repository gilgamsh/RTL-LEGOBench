// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_ram` (RTL module rvx_ram).
//
// RTL:      benchmark/library/rtl/rvx_ram.sv
// Contract: none (the RVX family has no frozen contract; the RTL is the
//           contract).
//
// Architecture-level companion: the contract view of a RAM is a byte-addressable
// memory with little-endian word reads, byte-strobed writes, an out-of-range
// guard and one-cycle read/write responses. The memory is kept as bytes here,
// which is a deliberately different implementation from the RTL's word array,
// so the pair cross-checks the RTL's byte-strobe logic.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "rvx_ram_params.h"

namespace cbb_sc {
namespace rvx_ram {

struct RamRequest {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
};

struct RamResponse {
  std::uint64_t read_data = 0;
  bool read_response = false;
  bool write_response = false;
};

inline std::ostream& operator<<(std::ostream& os, const RamRequest& request) {
  return os << "RamRequest{addr=0x" << std::hex << request.address << ",rd="
            << request.read_request << ",wr=" << request.write_request << std::dec
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const RamResponse& response) {
  return os << "RamResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",read_response=" << response.read_response
            << ",write_response=" << response.write_response << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct RamContractView {
  // Byte-addressable contract model, stepped once per clock.
  struct StepView {
    std::vector<std::uint8_t> memory;
    std::uint64_t read_data = 0;
    bool read_response = false;
    bool write_response = false;
    bool reset_delayed = false;

    StepView() : memory(P::kMemorySize, 0) {}

    void reset() {
      for (std::size_t i = 0; i < memory.size(); ++i) memory[i] = 0;
      read_data = 0;
      read_response = false;
      write_response = false;
      reset_delayed = false;
    }

    std::uint64_t read_word(std::uint64_t address) const {
      std::uint64_t word = 0;
      for (int b = 0; b < 4; ++b) {
        word |= static_cast<std::uint64_t>(
                    memory[(address + static_cast<std::uint64_t>(b)) %
                           static_cast<std::uint64_t>(P::kMemorySize)])
                << (8 * b);
      }
      return word;
    }

    void write_word(std::uint64_t address, std::uint64_t data, std::uint64_t strobe) {
      for (int b = 0; b < 4; ++b) {
        if ((strobe >> b) & 1u) {
          memory[(address + static_cast<std::uint64_t>(b)) %
                 static_cast<std::uint64_t>(P::kMemorySize)] =
              static_cast<std::uint8_t>((data >> (8 * b)) & 0xFFu);
        }
      }
    }

    RamResponse step(const RamRequest& request) {
      // The RTL delays reset by one cycle and holds every register while
      // reset_internal is high.
      const bool reset_internal = request.reset || reset_delayed;
      reset_delayed = request.reset;
      if (reset_internal) {
        read_data = 0;
        read_response = false;
        write_response = false;
        return snapshot();
      }
      const std::uint64_t address = request.address & P::kAddressMask;
      // The RTL latches read_data on EVERY clock from the current address, not
      // only on a read_request, so the port behaves like a registered view of
      // the addressed word.
      if (P::invalid_address(address)) {
        read_data = 0;  // out-of-range reads return zero
      } else {
        read_data = read_word(address);
      }
      // A write lands at the same edge the read data is captured, so a read
      // issued in the same cycle still returns the old contents.
      if (request.write_request && !P::invalid_address(address)) {
        write_word(address, request.write_data, request.write_strobe);
      }
      read_response = request.read_request;
      write_response = request.write_request;
      return snapshot();
    }

    RamResponse snapshot() const {
      RamResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxRamArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<RamRequest> req{"req"};
  sc_core::sc_fifo_out<RamResponse> rsp{"rsp"};

  static constexpr int kResponseLatency = 1;

  SC_HAS_PROCESS(RvxRamArch);
  explicit RvxRamArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename RamContractView<P>::StepView view;
    while (true) {
      const RamRequest request = req.read();
      const RamResponse response = view.step(request);
      wait(kResponseLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_ram
}  // namespace cbb_sc
