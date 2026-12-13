// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `baud_gen`.
//
// RTL:      benchmark/library/rtl/baud_gen.sv
// Contract: benchmark/library/contracts/uart_0001.json (module list)
//
// Architecture-level view: two independent dividers. TX divides by
// (i_baudrate << 3) + 7, RX divides by i_baudrate; each emits a one-cycle pulse
// and reports its enabled state. The TX/RX enables are sticky while the peer is
// busy (is_*_en_rg && !i_*_ready), which is what keeps a UART frame running
// after the request is dropped.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "baud_gen_params.h"

namespace cbb_sc {
namespace baud_gen {

struct BaudRequest {
  // tx_rst_n / rx_rst_n are the RTL's ASYNCHRONOUS ACTIVE-LOW resets.
  bool tx_rst_n = false;
  bool rx_rst_n = false;
  std::uint64_t baudrate = 0;
  bool tx_en = false;
  bool rx_en = false;
  bool tx_ready = false;
  bool rx_ready = false;
};

struct BaudResponse {
  bool rx_en = false;
  bool tx_baud_clk = false;
  bool rx_baud_clk = false;
  bool tx_state = false;
  bool rx_state = false;
};

inline std::ostream& operator<<(std::ostream& os, const BaudRequest& request) {
  return os << "BaudRequest{tx_rst_n=" << request.tx_rst_n << ",rx_rst_n=" << request.rx_rst_n
            << ",baudrate=" << request.baudrate << ",tx_en=" << request.tx_en
            << ",rx_en=" << request.rx_en << ",tx_ready=" << request.tx_ready
            << ",rx_ready=" << request.rx_ready << "}";
}

inline std::ostream& operator<<(std::ostream& os, const BaudResponse& response) {
  return os << "BaudResponse{rx_en=" << response.rx_en
            << ",tx_baud_clk=" << response.tx_baud_clk
            << ",rx_baud_clk=" << response.rx_baud_clk
            << ",tx_state=" << response.tx_state
            << ",rx_state=" << response.rx_state << "}";
}

inline std::uint64_t tx_baudcount(std::uint64_t baudrate) {
  // The RTL evaluates the whole expression at the 19-bit width of tx_baudcount.
  return (((baudrate & Params::kBaudMask) << 3) + 7) & Params::kTxCountMask;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BaudGenContractView {
  bool is_tx_en = false;
  std::uint64_t tx_count = 0;
  bool tx_baud = false;
  bool is_rx_en = false;
  std::uint64_t rx_count = 0;
  bool rx_baud = false;

  BaudResponse apply(const BaudRequest& request) {
    const std::uint64_t baudrate = request.baudrate & P::kBaudMask;
    const std::uint64_t tx_limit = ((baudrate << 3) + 7) & P::kTxCountMask;
    const std::uint64_t rx_limit = baudrate & P::kRxCountMask;

    // The enable terms read the PRE-edge sticky state, exactly like the RTL's
    // continuous assigns.
    const bool tx_enable = request.tx_en || (is_tx_en && !request.tx_ready);
    const bool rx_enable = request.rx_en || (is_rx_en && !request.rx_ready);

    if (!request.tx_rst_n) {
      is_tx_en = false;
      tx_baud = false;
      tx_count = 0;
    } else if (!tx_enable) {
      tx_baud = false;
      tx_count = 0;
      is_tx_en = false;
    } else {
      is_tx_en = true;
      if (tx_count == tx_limit) {
        tx_baud = true;
        tx_count = 0;
      } else {
        tx_baud = false;
        tx_count = (tx_count + 1) & P::kTxCountMask;
      }
    }

    if (!request.rx_rst_n) {
      is_rx_en = false;
      rx_baud = false;
      rx_count = 0;
    } else if (!rx_enable) {
      rx_baud = false;
      rx_count = 0;
      is_rx_en = false;
    } else {
      is_rx_en = true;
      if (rx_count == rx_limit) {
        rx_baud = true;
        rx_count = 0;
      } else {
        rx_baud = false;
        rx_count = (rx_count + 1) & P::kRxCountMask;
      }
    }

    BaudResponse response;
    response.rx_en = rx_enable;
    response.tx_baud_clk = tx_baud;
    response.rx_baud_clk = rx_baud;
    response.tx_state = is_tx_en;
    response.rx_state = is_rx_en;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BaudGenArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<BaudRequest> req{"req"};
  sc_core::sc_fifo_out<BaudResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(BaudGenArch);
  explicit BaudGenArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    BaudGenContractView<P> view;
    while (true) {
      const BaudRequest request = req.read();
      rsp.write(view.apply(request));
    }
  }
};

}  // namespace baud_gen
}  // namespace cbb_sc
