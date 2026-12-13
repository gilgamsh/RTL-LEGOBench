// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_bus` (RTL module rvx_bus).
//
// RTL:      benchmark/library/rtl/rvx_bus.sv
// Contract: none (the RTL is the contract).
//
// Architecture-level companion: the contract view of a bus is an address
// decoder that forwards a manager request to exactly one device and routes that
// device's response back, with the selection remembered for one cycle so the
// response can be matched. The decode here uses a base/size range test, which
// is an independent formulation of the RTL's mask arithmetic (equivalent for
// power-of-two region sizes).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rvx_bus_params.h"

namespace cbb_sc {
namespace rvx_bus {

struct BusRequest {
  std::uint64_t address = 0;
  bool read_request = false;
  bool write_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  std::uint64_t device_read_data = 0;   // packed, one 32-bit word per device
  std::uint64_t device_read_response = 0;
  std::uint64_t device_write_response = 0;
};

struct BusResponse {
  std::uint64_t read_data = 0;
  bool read_response = true;
  bool write_response = true;
  std::uint64_t device_address = 0;
  std::uint64_t device_read_request = 0;
  std::uint64_t device_write_request = 0;
  std::uint64_t device_write_data = 0;
  std::uint64_t device_write_strobe = 0;
};

inline std::ostream& operator<<(std::ostream& os, const BusRequest& request) {
  return os << "BusRequest{addr=0x" << std::hex << request.address << std::dec
            << ",rd=" << request.read_request << ",wr=" << request.write_request
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const BusResponse& response) {
  return os << "BusResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",read_response=" << response.read_response
            << ",write_response=" << response.write_response << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BusContractView {
  struct StepView {
    std::uint64_t device_sel_save = 0;
    std::uint64_t read_data = 0;
    bool read_response = true;
    bool write_response = true;

    void reset() {
      device_sel_save = 0;
      read_data = 0;
      read_response = true;
      write_response = true;
    }

    BusResponse step(const BusRequest& request) {
      std::uint64_t sel = 0;
      for (int i = 0; i < P::kNumDevices; ++i) {
        if (P::in_region(i, request.address)) sel |= (std::uint64_t{1} << i);
      }
      const bool any = sel != 0;
      // The selection register commits first; the response mux is
      // combinational on its new value.
      device_sel_save = ((request.read_request || request.write_request) && any)
                            ? sel
                            : 0;
      std::uint64_t rdata = 0;
      bool rresp = true, wresp = true;
      for (int i = 0; i < P::kNumDevices; ++i) {
        if ((device_sel_save >> i) & 1u) {
          rdata = (request.device_read_data >> (32 * i)) & P::kDataMask;
          rresp = ((request.device_read_response >> i) & 1u) != 0;
          wresp = ((request.device_write_response >> i) & 1u) != 0;
        }
      }
      read_data = rdata;
      read_response = rresp;
      write_response = wresp;
      BusResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      rsp.device_address = request.address & P::kAddressMask;
      rsp.device_read_request = sel & (request.read_request ? mask_of(P::kNumDevices) : 0);
      rsp.device_write_request = sel & (request.write_request ? mask_of(P::kNumDevices) : 0);
      rsp.device_write_data = request.write_data & P::kDataMask;
      rsp.device_write_strobe = request.write_strobe & mask_of(4);
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxBusArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<BusRequest> req{"req"};
  sc_core::sc_fifo_out<BusResponse> rsp{"rsp"};

  SC_HAS_PROCESS(RvxBusArch);
  explicit RvxBusArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename BusContractView<P>::StepView view;
    while (true) {
      const BusRequest request = req.read();
      const BusResponse response = view.step(request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_bus
}  // namespace cbb_sc
