// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `dig_stopwatch`.
//
// RTL:      benchmark/library/rtl/dig_stopwatch.sv
// Contract: benchmark/library/contracts/digital_stopwatch_0001.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's single
// always_ff block:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// The RTL reset is asynchronous active-high (`posedge reset`), hence the
// reset.pos() sensitivity.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "dig_stopwatch_params.h"

namespace cbb_sc {
namespace dig_stopwatch {

template <typename P = Params>
class DigStopwatchCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> tick_1hz{"tick_1hz"};
  sc_core::sc_out<std::uint64_t> seconds{"seconds"};
  sc_core::sc_out<std::uint64_t> minutes{"minutes"};
  sc_core::sc_out<bool> hour{"hour"};
  sc_core::sc_out<bool> second_pulse{"second_pulse"};
  sc_core::sc_out<bool> minute_pulse{"minute_pulse"};
  sc_core::sc_out<bool> hour_pulse{"hour_pulse"};
  sc_core::sc_out<bool> beep{"beep"};

  SC_HAS_PROCESS(DigStopwatchCycle);
  explicit DigStopwatchCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    seconds_ = 0;
    minutes_ = 0;
    hour_ = false;
    second_pulse_ = false;
    minute_pulse_ = false;
    hour_pulse_ = false;
    beep_ = false;
  }

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    bool n_sp = false, n_mp = false, n_hp = false;
    std::uint64_t n_s = seconds_, n_m = minutes_;
    bool n_hour = hour_, n_beep = beep_;
    if (tick_1hz.read()) {
      if (hour_ && minutes_ == 0 && seconds_ == 0) {
        n_beep = false;
      } else {
        if (beep_) n_beep = false;
        n_sp = true;
        if (seconds_ == P::kSecondsMax) {
          n_s = 0;
          n_mp = true;
          if (minutes_ == P::kMinutesMax) {
            n_m = 0;
            n_hour = true;
            n_hp = true;
            n_beep = true;
          } else {
            n_m = minutes_ + 1;
          }
        } else {
          n_s = seconds_ + 1;
        }
      }
    }
    seconds_ = n_s;
    minutes_ = n_m;
    hour_ = n_hour;
    second_pulse_ = n_sp;
    minute_pulse_ = n_mp;
    hour_pulse_ = n_hp;
    beep_ = n_beep;
  }

  void drive_outputs() {
    seconds.write(seconds_);
    minutes.write(minutes_);
    hour.write(hour_);
    second_pulse.write(second_pulse_);
    minute_pulse.write(minute_pulse_);
    hour_pulse.write(hour_pulse_);
    beep.write(beep_);
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    update_regs();
    drive_outputs();
  }

  std::uint64_t seconds_ = 0;
  std::uint64_t minutes_ = 0;
  bool hour_ = false;
  bool second_pulse_ = false;
  bool minute_pulse_ = false;
  bool hour_pulse_ = false;
  bool beep_ = false;
};

}  // namespace dig_stopwatch
}  // namespace cbb_sc
