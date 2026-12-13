// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_bulk_endp` (RTL module bulk_endp).
//
// RTL:      benchmark/library/rtl/usb_cdc_bulk_endp.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Architecture-level view: bulk_endp is a pure composition of the IN FIFO and
// the OUT FIFO behind one reset, so M_A is exactly the two contract views
// composed. The only endpoint-level logic is the reset:
//
//   rstn = rstn_i & ~bus_reset_i     (feeds both sub-FIFOs)
//   app_rstn = 0                     (USE_APP_CLK=0)
//
// Neither sub-FIFO's empty/full flags are exported by the endpoint.
#pragma once

#include <systemc>

#include <cstdint>
#include <deque>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "../usb_cdc_in_fifo/usb_cdc_in_fifo_arch.h"
#include "../usb_cdc_out_fifo/usb_cdc_out_fifo_arch.h"
#include "usb_cdc_bulk_endp_params.h"

namespace cbb_sc {
namespace usb_cdc_bulk_endp {

using usb_cdc_in_fifo::InFifoContractView;
using usb_cdc_in_fifo::InFifoOut;
using usb_cdc_out_fifo::OutFifoContractView;
using usb_cdc_out_fifo::OutFifoOut;

struct BulkEndpOut {
  InFifoOut in;
  OutFifoOut out;
};

inline std::ostream& operator<<(std::ostream& os, const BulkEndpOut& o) {
  return os << "BulkEndpOut{in=" << o.in << ",out=" << o.out << "}";
}

struct BulkEndpStim {
  bool rst_n = true;
  bool bus_reset = false;
  bool gate = false;
  bool app_in_valid = false;
  std::uint64_t app_in_data = 0;
  bool in_req = false;
  bool in_ready = false;
  bool in_data_ack = false;
  bool out_valid = false;
  std::uint64_t out_data = 0;
  bool out_err = false;
  bool out_ready = false;
  bool app_out_ready = false;
};

class BulkEndpContractView {
 public:
  void reset() {
    in_fifo.reset();
    out_fifo.reset();
  }

  BulkEndpOut step(const BulkEndpStim& s) {
    const bool rstn = s.rst_n && !s.bus_reset;
    BulkEndpOut o;
    o.in = in_fifo.step(rstn, s.gate, s.in_ready, s.in_req, s.in_data_ack,
                        s.app_in_valid, s.app_in_data);
    o.out = out_fifo.step(rstn, s.gate, s.out_valid, s.out_data, s.out_err,
                          s.out_ready, s.app_out_ready);
    return o;
  }

  InFifoContractView in_fifo;
  OutFifoContractView out_fifo;
};

// SC wrapper: transactional boundary for architecture composition checks.
class BulkEndpArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::uint64_t> in_bytes{"in_bytes"};
  sc_core::sc_fifo_out<std::uint64_t> in_drained{"in_drained"};
  sc_core::sc_fifo_in<std::uint64_t> out_bytes{"out_bytes"};
  sc_core::sc_fifo_out<std::uint64_t> out_drained{"out_drained"};

  SC_HAS_PROCESS(BulkEndpArch);
  explicit BulkEndpArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run_in);
    SC_THREAD(run_out);
  }

 private:
  void run_in() {
    while (true) {
      const std::uint64_t byte = in_bytes.read();
      wait(sc_core::sc_time(40, sc_core::SC_NS));
      in_drained.write(byte);
    }
  }

  void run_out() {
    while (true) {
      const std::uint64_t byte = out_bytes.read();
      wait(sc_core::sc_time(40, sc_core::SC_NS));
      out_drained.write(byte);
    }
  }
};

}  // namespace usb_cdc_bulk_endp
}  // namespace cbb_sc
