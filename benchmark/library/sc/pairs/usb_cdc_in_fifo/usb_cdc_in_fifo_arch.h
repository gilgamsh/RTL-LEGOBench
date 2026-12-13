// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_in_fifo` (RTL module in_fifo).
//
// RTL:      benchmark/library/rtl/usb_cdc_in_fifo.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Architecture-level view: the IN FIFO as a byte QUEUE of capacity
// IN_MAXPACKETSIZE, with the contract's three byte populations tracked
// explicitly instead of as a 9-slot memory plus four pointers:
//
//   * `buf`     bytes written and not yet sourced  (presented, unacked)
//   * `unacked` bytes sourced by the SIE but not yet confirmed by an ACK
//   * `pending` bytes written but not yet visible to the presented side
//
// `in_full_o` is high when the *confirmed* population (buf+unacked+pending)
// reaches the capacity, `in_valid_o` when `buf` is non-empty, `in_empty_o` when
// nothing is in flight. The app-side ready/valid pipeline is registered and
// mirrors the RTL's two-stage staging (app_in_valid_q / app_in_valid_qq).
#pragma once

#include <systemc>

#include <cstdint>
#include <deque>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_in_fifo_params.h"

namespace cbb_sc {
namespace usb_cdc_in_fifo {

struct InFifoOut {
  std::uint64_t data = 0;
  bool valid = false;
  bool full = false;
  bool empty = true;
  bool ready = false;
};

inline std::ostream& operator<<(std::ostream& os, const InFifoOut& o) {
  return os << "InFifoOut{data=0x" << std::hex << o.data << std::dec
            << ",valid=" << o.valid << ",full=" << o.full << ",empty=" << o.empty
            << ",ready=" << o.ready << "}";
}

// Contract-level functional view, usable without a simulation kernel. One
// `step` per clk_i cycle; the app-side pipeline is clocked every cycle, the
// pointer/queue state only on a clk_gate_i cycle.
class InFifoContractView {
 public:
  void reset() {
    buf_.clear();
    unacked_.clear();
    pending_.clear();
    data_q_ = 0;
    valid_q_ = false;
    valid_qq_ = false;
    ready_q_ = false;
  }

  InFifoOut step(bool rst_n, bool gate, bool in_ready, bool in_req, bool in_ack,
                 bool app_valid, std::uint64_t app_data) {
    if (!rst_n) {
      reset();
      return outputs();
    }
    const std::size_t unconfirmed = buf_.size() + unacked_.size() + pending_.size();
    const bool full_pre = unconfirmed == static_cast<std::size_t>(Params::kInLength - 1);
    const bool app_take = app_valid && ready_q_;

    std::deque<std::uint64_t> nbuf = buf_;
    std::deque<std::uint64_t> nun = unacked_;
    std::deque<std::uint64_t> npen = pending_;
    bool nvq = valid_q_;
    bool nvqq = valid_qq_;
    bool nrq = ready_q_;
    std::uint64_t ndq = data_q_;

    if (gate) {
      if (!full_pre && valid_qq_) {
        npen.push_back(data_q_);  // mem[in_last_q] <= app_in_data_q
      }
      nvqq = valid_q_;
      if (in_ready) {  // in_last_qq <= in_last_q
        nbuf.insert(nbuf.end(), npen.begin(), npen.end());
        npen.clear();
      }
      if (!full_pre && valid_qq_) {  // FIFO accepted the staged byte
        nvq = false;
        nvqq = false;
        nrq = true;
      }
      if (in_ready) {
        if (in_req) {  // in_first_qq <= in_first_q: re-present the unacked bytes
          nbuf.insert(nbuf.begin(), nun.begin(), nun.end());
          nun.clear();
        } else if (in_ack) {  // in_first_q <= in_first_qq
          nun.clear();
        } else if (!nbuf.empty()) {  // in_first_qq advances
          nun.push_back(nbuf.front());
          nbuf.pop_front();
        }
      }
    }
    if (!valid_q_) {
      nrq = true;
    }
    if (app_take) {
      ndq = app_data & Params::kDataMask;
      nvq = true;
      if (gate) {
        nvqq = true;
      }
      nrq = false;
    }

    buf_ = nbuf;
    unacked_ = nun;
    pending_ = npen;
    data_q_ = ndq;
    valid_q_ = nvq;
    valid_qq_ = nvqq;
    ready_q_ = nrq;
    return outputs();
  }

  InFifoOut outputs() const {
    InFifoOut o;
    o.data = buf_.empty() ? 0 : buf_.front();
    o.valid = !buf_.empty();
    const std::size_t n = buf_.size() + unacked_.size() + pending_.size();
    o.full = n == static_cast<std::size_t>(Params::kInLength - 1);
    o.empty = (n == 0) && !valid_qq_;
    o.ready = ready_q_;
    return o;
  }

  // Bytes written but not yet sourced by the SIE (in_last_q - in_first_qq).
  std::size_t presented_pending() const { return buf_.size() + pending_.size(); }

  // Head of the presented queue, i.e. the byte the SIE sources next.
  std::uint64_t presented_head() const { return buf_.empty() ? 0 : buf_.front(); }

  // Architectural occupancy, for the testbench's independent checks.
  std::size_t occupancy() const { return buf_.size() + unacked_.size() + pending_.size(); }

 private:
  std::deque<std::uint64_t> buf_;
  std::deque<std::uint64_t> unacked_;
  std::deque<std::uint64_t> pending_;
  std::uint64_t data_q_ = 0;
  bool valid_q_ = false;
  bool valid_qq_ = false;
  bool ready_q_ = false;
};

// SC wrapper: transactional boundary for architecture composition checks.
class InFifoArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::uint64_t> bytes{"bytes"};
  sc_core::sc_fifo_out<std::uint64_t> drained{"drained"};

  SC_HAS_PROCESS(InFifoArch);
  explicit InFifoArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const std::uint64_t byte = bytes.read();
      // FIFO order preserved; one clk_gate_i period of latency per byte.
      wait(sc_core::sc_time(40, sc_core::SC_NS));  // BIT_SAMPLES clk_i cycles
      drained.write(byte);
    }
  }
};

}  // namespace usb_cdc_in_fifo
}  // namespace cbb_sc
