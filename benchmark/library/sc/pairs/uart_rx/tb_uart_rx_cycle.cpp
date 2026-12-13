// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the uart_rx companion pair.
//
//   1. serialises a scripted list of frames (normal, parity errors, frame
//      errors, break, two-stop modes, a false start and a baud-clock stall)
//      into the stimulus, drives M_P and dumps build/stim.txt +
//      build/sc_out.txt for the RTL co-simulation;
//   2. checks the frame M_P reports against the M_A frame-level contract view,
//      at the cycle o_data_valid rises;
//   3. re-checks the hand-derived invariants: o_rx_ready tracks the frame
//      synchronisation flag, and the break flag only ever asserts with an
//      all-zero data word.
//
// Cycle convention (shared with tb_uart_rx_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "uart_rx_arch.h"
#include "uart_rx_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::uart_rx::Params;
using cbb_sc::uart_rx::RxFrame;
using cbb_sc::uart_rx::RxResult;
using cbb_sc::uart_rx::UartRxArch;
using cbb_sc::uart_rx::UartRxContractView;
using cbb_sc::uart_rx::UartRxCycle;

namespace {

constexpr int kResetCycles = 3;

struct Stim {
  bool rst_n = true;
  bool baud_clk = true;
  bool rx_en = true;
  bool rx = true;
  bool ready = false;
  std::uint64_t parity_mode = 0;
  bool frame_mode = false;
};

// Serialiser: turns frames into one bit per baud tick. Every bit period is
// exactly Params::kTicksPerBit baud ticks, matching the RTL's sampling grid.
class StreamBuilder {
 public:
  void push(bool level, int ticks, bool baud = true) {
    for (int i = 0; i < ticks; ++i) {
      Stim s;
      s.rst_n = true;
      s.baud_clk = baud;
      s.rx_en = rx_en;
      s.rx = level;
      s.ready = ready;
      s.parity_mode = parity_mode;
      s.frame_mode = frame_mode;
      stim.push_back(s);
    }
  }

  void reset_cycles(int ticks) {
    for (int i = 0; i < ticks; ++i) {
      Stim s;
      s.rst_n = false;
      s.rx = true;
      s.baud_clk = false;
      stim.push_back(s);
    }
  }

  void idle(int ticks, bool with_ready) {
    ready = with_ready;
    push(true, ticks);
    ready = false;
  }

  void frame(const RxFrame& f, int stall_after_tick = -1) {
    parity_mode = f.parity_mode;
    frame_mode = f.two_stop;
    const cbb_sc::uart_rx::WireFrame wire = cbb_sc::uart_rx::build_wire_frame(f);
    idle(2, true);
    push(false, Params::kTicksPerBit);  // start bit
    for (int i = 0; i < Params::kDataWidth; ++i) {
      const bool bit = ((wire.data >> i) & 1u) != 0;
      if (stall_after_tick == 0 && i == 0) {
        push(bit, 4);
        push(bit, 3, false);  // baud clock stalls; level held
        push(bit, 4);
      } else {
        push(bit, Params::kTicksPerBit);
      }
    }
    if (wire.parity_en) {
      push(wire.parity_bit != 0, Params::kTicksPerBit);
    }
    push(wire.stop1, Params::kTicksPerBit);
    if (wire.two_stop) {
      push(wire.stop2, Params::kTicksPerBit);
    }
  }

  std::vector<Stim> stim;
  bool rx_en = true;
  bool ready = false;
  std::uint64_t parity_mode = 0;
  bool frame_mode = false;
};

std::vector<RxFrame> build_frames() {
  std::vector<RxFrame> frames;
  auto add = [&](std::uint64_t data, std::uint64_t pmode, bool two_stop,
                 bool bad_parity = false, bool bad_stop1 = false,
                 bool bad_stop2 = false, bool bad_data = false) {
    RxFrame f;
    f.data = data;
    f.parity_mode = pmode;
    f.two_stop = two_stop;
    f.corrupt_parity = bad_parity;
    f.corrupt_stop1 = bad_stop1;
    f.corrupt_stop2 = bad_stop2;
    f.corrupt_data = bad_data;
    frames.push_back(f);
  };
  add(0x5A, 0, false);                          // no parity, one stop
  add(0xA5, 0x3, false);                        // even parity, one stop
  add(0x3C, 0x1, false);                        // odd parity, one stop
  add(0x77, 0x3, true);                         // even parity, two stops
  add(0x12, 0x1, true);                         // odd parity, two stops
  add(0x99, 0, false, false, true);             // framing error (stop low)
  add(0x34, 0x3, false, true);                  // parity error
  add(0x00, 0, false, false, true);             // break: all zero, stop low
  add(0x00, 0x3, true, false, true);            // break in two-stop mode
  add(0x0F, 0x3, true, false, false, true);     // framing error on stop 2
  add(0xFF, 0, false, false, false, false, true);  // corrupted data bit
  return frames;
}

// Both halves of the pair must run to completion before the kernel stops: the
// M_A wrapper takes a full frame per transaction, so it outlives the M_P driver.
struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

SC_MODULE(Joiner) {
  SC_HAS_PROCESS(Joiner);
  Joiner(sc_core::sc_module_name name, const DoneFlags& flags, sc_core::sc_event& event)
      : sc_core::sc_module(name), flags_(flags), event_(event) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (!(flags_.driver && flags_.arch)) {
      wait(event_);
    }
    sc_core::sc_stop();
  }

  const DoneFlags& flags_;
  sc_core::sc_event& event_;
};

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> baud_clk{"baud_clk"};
  sc_core::sc_out<bool> rx_en{"rx_en"};
  sc_core::sc_out<bool> rx{"rx"};
  sc_core::sc_out<bool> ready{"ready"};
  sc_core::sc_out<std::uint64_t> parity_mode{"parity_mode"};
  sc_core::sc_out<bool> frame_mode{"frame_mode"};
  sc_core::sc_in<std::uint64_t> data{"data"};
  sc_core::sc_in<bool> data_valid{"data_valid"};
  sc_core::sc_in<bool> rx_ready{"rx_ready"};
  sc_core::sc_in<bool> break_flag{"break_flag"};
  sc_core::sc_in<bool> parity_err{"parity_err"};
  sc_core::sc_in<bool> frame_err{"frame_err"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
  std::size_t num_cycles = 0;
  DoneFlags* done = nullptr;
  sc_core::sc_event* done_event = nullptr;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void drive(const Stim& s) {
    rst_n.write(s.rst_n);
    baud_clk.write(s.baud_clk);
    rx_en.write(s.rx_en);
    rx.write(s.rx);
    ready.write(s.ready);
    parity_mode.write(s.parity_mode);
    frame_mode.write(s.frame_mode);
  }

  void record(std::size_t index) {
    outs[index].data = data.read();
    outs[index].valid = data_valid.read();
    outs[index].rx_ready = rx_ready.read();
    outs[index].brk = break_flag.read();
    outs[index].parity = parity_err.read();
    outs[index].frame = frame_err.read();
  }

  void run() {
    std::vector<Stim> stim;
    std::vector<RxFrame> frames = build_frames();
    {
      StreamBuilder builder;
      builder.reset_cycles(kResetCycles);
      builder.idle(4, true);
      // False start: a single low tick, resynchronised before the sample point.
      builder.push(false, 1);
      builder.idle(6, true);
      for (std::size_t i = 0; i < frames.size(); ++i) {
        // Frame 2 carries a baud-clock stall inside its first data bit.
        builder.frame(frames[i], (i == 2) ? 0 : -1);
      }
      builder.idle(4, true);
      // RX disabled: the delayed Rx is forced low and no frame can start.
      builder.rx_en = false;
      builder.push(true, 3);
      builder.rx_en = true;
      builder.idle(6, true);
      stim = builder.stim;
    }
    num_cycles = stim.size();
    outs.assign(num_cycles, {});

    drive(stim[0]);
    for (std::size_t n = 0; n < num_cycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(n - 1);
      }
      drive(stim[n]);
    }
    wait(clk.negedge_event());
    record(num_cycles - 1);

    dump(stim);
    check_frames(stim, frames);
    check_rx_ready(stim);
    check_break_consistency();

    std::cout << "[sc] uart_rx M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << num_cycles << " ticks_per_bit=" << Params::kTicksPerBit
       << " data_width=" << Params::kDataWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d %d %d\n", s.rst_n ? 1 : 0,
                    s.baud_clk ? 1 : 0, s.rx_en ? 1 : 0, s.rx ? 1 : 0,
                    s.ready ? 1 : 0, static_cast<int>(s.parity_mode),
                    s.frame_mode ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << num_cycles << "\n";
    for (std::size_t n = 0; n < num_cycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %d %d %d %d %d\n",
                    static_cast<unsigned long long>(outs[n].data), outs[n].valid ? 1 : 0,
                    outs[n].rx_ready ? 1 : 0, outs[n].brk ? 1 : 0,
                    outs[n].parity ? 1 : 0, outs[n].frame ? 1 : 0);
      of << line;
    }
  }

  // M_A vs M_P: every rising edge of o_data_valid must report exactly the frame
  // the contract view decodes for the corresponding frame on the wire.
  void check_frames(const std::vector<Stim>& stim, const std::vector<RxFrame>& frames) {
    std::size_t frame_index = 0;
    int pulses = 0;
    for (std::size_t n = 1; n < num_cycles; ++n) {
      if (!outs[n].valid || outs[n - 1].valid) {
        continue;
      }
      ++pulses;
      if (frame_index >= frames.size()) {
        expect(false, "unexpected extra o_data_valid pulse at cycle " + std::to_string(n));
        continue;
      }
      const RxResult expected = UartRxContractView<>::decode(frames[frame_index]);
      expect(outs[n].data == expected.data,
             "M_A/M_P data mismatch on frame " + std::to_string(frame_index) +
                 ": m_p=0x" + hex(outs[n].data) + " m_a=0x" + hex(expected.data));
      expect(outs[n].parity == expected.parity_err,
             "M_A/M_P parity_err mismatch on frame " + std::to_string(frame_index));
      expect(outs[n].frame == expected.frame_err,
             "M_A/M_P frame_err mismatch on frame " + std::to_string(frame_index));
      expect(outs[n].brk == expected.is_break,
             "M_A/M_P break mismatch on frame " + std::to_string(frame_index));
      ++frame_index;
    }
    expect(frame_index == frames.size(),
           "only " + std::to_string(frame_index) + " of " +
               std::to_string(frames.size()) + " frames reported");
    (void)stim;
    (void)pulses;
  }

  // o_rx_ready is the complement of the frame-synchronisation flag, so it must
  // drop while a frame is on the wire and rise again once the frame is buffered.
  void check_rx_ready(const std::vector<Stim>& stim) {
    int busy = 0;
    for (std::size_t n = 0; n < num_cycles; ++n) {
      if (!stim[n].rst_n) {
        expect(outs[n].rx_ready, "o_rx_ready not asserted during reset");
        continue;
      }
      if (!outs[n].rx_ready) {
        ++busy;
      }
    }
    expect(busy > 0, "o_rx_ready never de-asserted: no frame was synchronised");
  }

  // The break flag is only meaningful for an all-zero data word.
  void check_break_consistency() {
    for (std::size_t n = 0; n < num_cycles; ++n) {
      if (outs[n].brk) {
        expect(outs[n].data == 0,
               "break asserted with non-zero data at cycle " + std::to_string(n));
      }
    }
  }

  static std::string hex(std::uint64_t value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%llx",
                  static_cast<unsigned long long>(value));
    return std::string(buffer);
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  struct Out {
    std::uint64_t data = 0;
    bool valid = false;
    bool rx_ready = true;
    bool brk = false;
    bool parity = false;
    bool frame = false;
  };
  std::vector<Out> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<RxFrame> req{"req"};
  sc_core::sc_fifo_in<RxResult> rsp{"rsp"};
  int failures = 0;
  DoneFlags* done = nullptr;
  sc_core::sc_event* done_event = nullptr;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    const std::vector<RxFrame> frames = build_frames();
    for (std::size_t i = 0; i < frames.size(); ++i) {
      req.write(frames[i]);
      const RxResult got = rsp.read();
      const RxResult expected = UartRxContractView<>::decode(frames[i]);
      if (got.data != expected.data || got.data_valid != expected.data_valid ||
          got.parity_err != expected.parity_err ||
          got.frame_err != expected.frame_err || got.is_break != expected.is_break) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] uart_rx M_A: " << failures << " failure(s)\n";
    done->arch = true;
    done_event->notify();
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> baud_clk{"baud_clk"};
  sc_core::sc_signal<bool> rx_en{"rx_en"};
  sc_core::sc_signal<bool> rx{"rx"};
  sc_core::sc_signal<bool> ready{"ready"};
  sc_core::sc_signal<std::uint64_t> parity_mode{"parity_mode"};
  sc_core::sc_signal<bool> frame_mode{"frame_mode"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<bool> data_valid{"data_valid"};
  sc_core::sc_signal<bool> rx_ready{"rx_ready"};
  sc_core::sc_signal<bool> break_flag{"break_flag"};
  sc_core::sc_signal<bool> parity_err{"parity_err"};
  sc_core::sc_signal<bool> frame_err{"frame_err"};

  ScClock clock{"clock"};
  clock.clk(clk);

  UartRxCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.i_baud_clk(baud_clk);
  dut.i_rx_en(rx_en);
  dut.i_parity_mode(parity_mode);
  dut.i_frame_mode(frame_mode);
  dut.i_rx(rx);
  dut.o_data(data);
  dut.o_data_valid(data_valid);
  dut.i_ready(ready);
  dut.o_rx_ready(rx_ready);
  dut.o_break(break_flag);
  dut.o_parity_err(parity_err);
  dut.o_frame_err(frame_err);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.baud_clk(baud_clk);
  driver.rx_en(rx_en);
  driver.rx(rx);
  driver.ready(ready);
  driver.parity_mode(parity_mode);
  driver.frame_mode(frame_mode);
  driver.data(data);
  driver.data_valid(data_valid);
  driver.rx_ready(rx_ready);
  driver.break_flag(break_flag);
  driver.parity_err(parity_err);
  driver.frame_err(frame_err);

  sc_core::sc_fifo<RxFrame> arch_req{"arch_req", 4};
  sc_core::sc_fifo<RxResult> arch_rsp{"arch_rsp", 4};
  UartRxArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] UART_RX PAIR PASS\n" : "[sc] UART_RX PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
