// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the uart_tx companion pair.
//
//   1. presents a scripted list of frames (both parities, one and two stop
//      bits, break, plus a spurious i_data_valid while busy), drives M_P and
//      dumps build/stim.txt + build/sc_out.txt;
//   2. checks the serial bit sequence M_P emits against the M_A frame-level
//      contract view, capturing exactly the window between o_ready falling and
//      rising again;
//   3. re-checks the handshake invariant: i_data_valid is ignored unless
//      o_ready is high.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "uart_tx_arch.h"
#include "uart_tx_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::uart_tx::frame_length;
using cbb_sc::uart_tx::TxBits;
using cbb_sc::uart_tx::TxFrame;
using cbb_sc::uart_tx::UartTxArch;
using cbb_sc::uart_tx::UartTxContractView;
using cbb_sc::uart_tx::UartTxCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kIdleGap = 2;

struct Stim {
  bool rst_n = true;
  bool baud_clk = true;
  std::uint64_t parity_mode = 0;
  bool frame_mode = false;
  bool break_en = false;
  std::uint64_t data = 0;
  bool data_valid = false;
};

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

std::vector<TxFrame> build_frames() {
  std::vector<TxFrame> frames;
  auto add = [&](std::uint64_t data, std::uint64_t pmode, bool two_stop, bool brk) {
    TxFrame f;
    f.data = data;
    f.parity_mode = pmode;
    f.frame_mode = two_stop;
    f.break_en = brk;
    frames.push_back(f);
  };
  add(0x5A, 0, false, false);    // no parity, one stop
  add(0xA5, 0x3, false, false);  // even parity, one stop
  add(0x3C, 0x1, false, false);  // odd parity, one stop
  add(0x77, 0x3, true, false);   // even parity, two stops
  add(0x12, 0x1, true, false);   // odd parity, two stops
  add(0xEE, 0, false, true);     // break, no parity
  add(0x11, 0x3, false, true);   // break, even parity
  add(0x00, 0, false, false);    // all-zero word, no break
  add(0xFF, 0x3, true, false);   // all-ones word, two stops
  return frames;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> baud_clk{"baud_clk"};
  sc_core::sc_out<std::uint64_t> parity_mode{"parity_mode"};
  sc_core::sc_out<bool> frame_mode{"frame_mode"};
  sc_core::sc_out<bool> break_en{"break_en"};
  sc_core::sc_out<std::uint64_t> data{"data"};
  sc_core::sc_out<bool> data_valid{"data_valid"};
  sc_core::sc_in<bool> ready{"ready"};
  sc_core::sc_in<bool> tx{"tx"};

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
    parity_mode.write(s.parity_mode);
    frame_mode.write(s.frame_mode);
    break_en.write(s.break_en);
    data.write(s.data);
    data_valid.write(s.data_valid);
  }

  void run() {
    const std::vector<TxFrame> frames = build_frames();
    std::vector<int> accept(frames.size(), 0);
    // The FSM accepts at the first IDLE cycle with o_ready already high, and
    // spends frame_length + 2 further cycles before it is ready again.
    int cycle = kResetCycles + kIdleGap;
    for (std::size_t i = 0; i < frames.size(); ++i) {
      accept[i] = cycle;
      cycle += frame_length(frames[i]) + 3;
    }
    num_cycles = static_cast<std::size_t>(cycle + 6);

    std::vector<Stim> stim(num_cycles);
    for (std::size_t n = 0; n < num_cycles; ++n) {
      Stim s;
      s.rst_n = static_cast<int>(n) >= kResetCycles;
      s.baud_clk = s.rst_n;
      // Hold the frame's controls until the next accept.
      std::size_t idx = 0;
      bool have = false;
      for (std::size_t i = 0; i < frames.size(); ++i) {
        if (static_cast<int>(n) >= accept[i]) {
          idx = i;
          have = true;
        }
      }
      if (have) {
        s.parity_mode = frames[idx].parity_mode;
        s.frame_mode = frames[idx].frame_mode;
        s.break_en = frames[idx].break_en;
        s.data = frames[idx].data;
      }
      for (std::size_t i = 0; i < frames.size(); ++i) {
        if (static_cast<int>(n) == accept[i]) {
          s.data_valid = true;
        }
      }
      // Spurious valid while the FSM is busy with frame 2: must be ignored.
      if (static_cast<int>(n) == accept[2] + 3) {
        s.data_valid = true;
        s.data = 0x3A;
      }
      stim[n] = s;
    }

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

    dump(stim, accept, frames);
    check_frames(frames, accept);
    check_ignored_valid(frames, accept);

    std::cout << "[sc] uart_tx M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void record(std::size_t index) {
    outs[index].tx = tx.read();
    outs[index].ready = ready.read();
  }

  void dump(const std::vector<Stim>& stim, const std::vector<int>& accept,
            const std::vector<TxFrame>& frames) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << num_cycles << " frames=" << frames.size() << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d %02llx %d\n", s.rst_n ? 1 : 0,
                    s.baud_clk ? 1 : 0, static_cast<int>(s.parity_mode),
                    s.frame_mode ? 1 : 0, s.break_en ? 1 : 0,
                    static_cast<unsigned long long>(s.data), s.data_valid ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << num_cycles << "\n";
    for (std::size_t n = 0; n < num_cycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%d %d\n", outs[n].tx ? 1 : 0,
                    outs[n].ready ? 1 : 0);
      of << line;
    }
    // Frame start cycles, for the co-simulation report.
    std::ofstream ff(stim_path + ".frames");
    for (std::size_t i = 0; i < accept.size(); ++i) {
      ff << accept[i] << " " << frame_length(frames[i]) << "\n";
    }
  }

  // Capture exactly the window between o_ready falling and rising again: that
  // window contains the frame bits, one per baud tick.
  void check_frames(const std::vector<TxFrame>& frames, const std::vector<int>& accept) {
    for (std::size_t i = 0; i < frames.size(); ++i) {
      const std::size_t start = static_cast<std::size_t>(accept[i]);
      std::size_t fall = start;
      while (fall < num_cycles && outs[fall].ready) {
        ++fall;
      }
      std::size_t rise = fall;
      while (rise < num_cycles && !outs[rise].ready) {
        ++rise;
      }
      const TxBits expected = UartTxContractView<>::encode(frames[i]);
      const std::size_t got_len = rise > fall ? rise - fall - 1 : 0;
      expect(got_len == static_cast<std::size_t>(expected.length),
             "frame " + std::to_string(i) + ": emitted " + std::to_string(got_len) +
                 " bits, expected " + std::to_string(expected.length));
      for (std::size_t j = 0; j < got_len && j < static_cast<std::size_t>(expected.length);
           ++j) {
        const bool got = outs[fall + 1 + j].tx;
        const bool want = expected.bits[j];
        expect(got == want,
               "frame " + std::to_string(i) + " bit " + std::to_string(j) +
                   ": m_p=" + std::to_string(got ? 1 : 0) +
                   " m_a=" + std::to_string(want ? 1 : 0));
      }
      // The line must be idle high before and after the frame.
      expect(outs[fall].tx, "frame " + std::to_string(i) + ": line low before start bit");
      expect(outs[rise].tx, "frame " + std::to_string(i) + ": line not idle after stop bit");
    }
  }

  // The spurious i_data_valid presented while frame 2 is on the wire must not
  // have been latched: frame 3 must still encode its own data.
  void check_ignored_valid(const std::vector<TxFrame>& frames,
                           const std::vector<int>& accept) {
    const std::size_t start = static_cast<std::size_t>(accept[3]);
    std::size_t fall = start;
    while (fall < num_cycles && outs[fall].ready) {
      ++fall;
    }
    const TxBits expected = UartTxContractView<>::encode(frames[3]);
    std::uint64_t got_word = 0;
    // fall+1 is the start bit, so the data bits start at fall+2.
    for (int b = 0; b < 8; ++b) {
      got_word |= (outs[fall + 2 + static_cast<std::size_t>(b)].tx ? 1ull : 0ull) << b;
    }
    std::uint64_t want_word = 0;
    for (int b = 0; b < 8; ++b) {
      want_word |= (expected.bits[static_cast<std::size_t>(1 + b)] ? 1ull : 0ull) << b;
    }
    expect(got_word == want_word,
           "spurious i_data_valid was latched: got 0x" + hex(got_word) + " want 0x" +
               hex(want_word));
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
    bool tx = true;
    bool ready = true;
  };
  std::vector<Out> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<TxFrame> req{"req"};
  sc_core::sc_fifo_in<TxBits> rsp{"rsp"};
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
    const std::vector<TxFrame> frames = build_frames();
    for (std::size_t i = 0; i < frames.size(); ++i) {
      req.write(frames[i]);
      const TxBits got = rsp.read();
      const TxBits expected = UartTxContractView<>::encode(frames[i]);
      if (got.length != expected.length) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << " length\n";
        continue;
      }
      for (int j = 0; j < got.length; ++j) {
        if (got.bits[static_cast<std::size_t>(j)] !=
            expected.bits[static_cast<std::size_t>(j)]) {
          ++failures;
          std::cout << "[sc] FAIL: M_A wrapper transaction " << i << " bit " << j << "\n";
        }
      }
    }
    std::cout << "[sc] uart_tx M_A: " << failures << " failure(s)\n";
    done->arch = true;
    done_event->notify();
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> baud_clk{"baud_clk"};
  sc_core::sc_signal<std::uint64_t> parity_mode{"parity_mode"};
  sc_core::sc_signal<bool> frame_mode{"frame_mode"};
  sc_core::sc_signal<bool> break_en{"break_en"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<bool> data_valid{"data_valid"};
  sc_core::sc_signal<bool> ready{"ready"};
  sc_core::sc_signal<bool> tx{"tx"};

  ScClock clock{"clock"};
  clock.clk(clk);

  UartTxCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.i_baud_clk(baud_clk);
  dut.i_parity_mode(parity_mode);
  dut.i_frame_mode(frame_mode);
  dut.i_break_en(break_en);
  dut.i_data(data);
  dut.i_data_valid(data_valid);
  dut.o_ready(ready);
  dut.o_tx(tx);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.baud_clk(baud_clk);
  driver.parity_mode(parity_mode);
  driver.frame_mode(frame_mode);
  driver.break_en(break_en);
  driver.data(data);
  driver.data_valid(data_valid);
  driver.ready(ready);
  driver.tx(tx);

  sc_core::sc_fifo<TxFrame> arch_req{"arch_req", 4};
  sc_core::sc_fifo<TxBits> arch_rsp{"arch_rsp", 4};
  UartTxArch<> arch{"arch"};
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
  std::cout << (failures == 0 ? "[sc] UART_TX PAIR PASS\n" : "[sc] UART_TX PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
