// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `dig_stopwatch`.
//
// RTL:      benchmark/library/rtl/dig_stopwatch.sv
// Contract: benchmark/library/contracts/digital_stopwatch_0001.json
//
// Architecture-level companion: untimed contract view of the counter. One
// architectural transaction is one tick; the rollover pulses and the held beep
// are exposed as the contract declares them.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "dig_stopwatch_params.h"

namespace cbb_sc {
namespace dig_stopwatch {

struct WatchRequest {
  bool tick = false;
};

struct WatchResponse {
  std::uint64_t seconds = 0;
  std::uint64_t minutes = 0;
  bool hour = false;
  bool second_pulse = false;
  bool minute_pulse = false;
  bool hour_pulse = false;
  bool beep = false;
};

inline std::ostream& operator<<(std::ostream& os, const WatchRequest& request) {
  return os << "WatchRequest{tick=" << request.tick << "}";
}

inline std::ostream& operator<<(std::ostream& os, const WatchResponse& response) {
  return os << "WatchResponse{" << response.hour << ":" << response.minutes << ":"
            << response.seconds << ",beep=" << response.beep << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct WatchContractView {
  // Untimed, stateful step view: one architectural transaction = one tick
  // cycle. Outputs are the post-edge register values, matching the RTL.
  struct StepView {
    std::uint64_t seconds = 0;
    std::uint64_t minutes = 0;
    bool hour = false;
    bool second_pulse = false;
    bool minute_pulse = false;
    bool hour_pulse = false;
    bool beep = false;

    void reset() {
      seconds = 0;
      minutes = 0;
      hour = false;
      second_pulse = false;
      minute_pulse = false;
      hour_pulse = false;
      beep = false;
    }

    WatchResponse step(bool rst, bool tick) {
      if (rst) {
        reset();
        return snapshot();
      }
      bool n_sp = false, n_mp = false, n_hp = false;
      std::uint64_t n_s = seconds, n_m = minutes;
      bool n_hour = hour, n_beep = beep;
      if (tick) {
        if (hour && minutes == 0 && seconds == 0) {
          // Terminal: the first tick after the rollover only clears the beep.
          n_beep = false;
        } else {
          if (beep) n_beep = false;
          n_sp = true;
          if (seconds == P::kSecondsMax) {
            n_s = 0;
            n_mp = true;
            if (minutes == P::kMinutesMax) {
              n_m = 0;
              n_hour = true;
              n_hp = true;
              n_beep = true;
            } else {
              n_m = minutes + 1;
            }
          } else {
            n_s = seconds + 1;
          }
        }
      }
      seconds = n_s;
      minutes = n_m;
      hour = n_hour;
      second_pulse = n_sp;
      minute_pulse = n_mp;
      hour_pulse = n_hp;
      beep = n_beep;
      return snapshot();
    }

    WatchResponse snapshot() const {
      WatchResponse rsp;
      rsp.seconds = seconds;
      rsp.minutes = minutes;
      rsp.hour = hour;
      rsp.second_pulse = second_pulse;
      rsp.minute_pulse = minute_pulse;
      rsp.hour_pulse = hour_pulse;
      rsp.beep = beep;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DigStopwatchArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<WatchRequest> req{"req"};
  sc_core::sc_fifo_out<WatchResponse> rsp{"rsp"};

  SC_HAS_PROCESS(DigStopwatchArch);
  explicit DigStopwatchArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename WatchContractView<P>::StepView view;
    while (true) {
      const WatchRequest request = req.read();
      const WatchResponse response = view.step(false, request.tick);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace dig_stopwatch
}  // namespace cbb_sc
