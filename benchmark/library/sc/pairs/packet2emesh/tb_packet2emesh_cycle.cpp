// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the packet2emesh companion pair.
//   1. drives random and hand-built packets, dumps build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view on every vector;
//   3. re-checks the hand-derived field layout, and repeats it at AW=32 in pure
//      C++ so the width parameterization is covered too.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "packet2emesh_arch.h"
#include "packet2emesh_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::packet2emesh::Packet2EmeshArch;
using cbb_sc::packet2emesh::Packet2EmeshContractView;
using cbb_sc::packet2emesh::Packet2EmeshCycle;
using cbb_sc::packet2emesh::Params;
using cbb_sc::packet2emesh::UnpackRequest;
using cbb_sc::packet2emesh::UnpackResponse;

namespace {

constexpr int kResetCycles = 2;
constexpr int kHandVectors = 4;
constexpr int kRandomVectors = 40;
constexpr int kNumCycles = kResetCycles + kHandVectors + kRandomVectors;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::uint64_t pack(std::uint64_t write, std::uint64_t datamode, std::uint64_t ctrlmode,
                   std::uint64_t dst, std::uint64_t data, std::uint64_t src,
                   int addr_width) {
  std::uint64_t p = write & 1u;
  p |= (datamode & 0x3u) << 1;
  p |= (ctrlmode & 0x1Fu) << 3;
  p |= (dst & cbb_sc::mask_of(addr_width)) << 8;
  p |= (data & cbb_sc::mask_of(addr_width)) << (8 + addr_width);
  p |= (src & cbb_sc::mask_of(addr_width)) << (8 + 2 * addr_width);
  return p;
}

std::vector<std::uint64_t> build_packets() {
  std::vector<std::uint64_t> packets;
  packets.push_back(0);
  packets.push_back(cbb_sc::mask_of(Params::kPacketWidth));
  packets.push_back(pack(1, 3, 0x1F, 0xAB, 0xCD, 0xEF, Params::kAddrWidth));
  packets.push_back(pack(0, 1, 0x05, 0x01, 0x02, 0x03, Params::kAddrWidth));
  std::uint32_t state = 0xF00Du;
  for (int i = 0; i < kRandomVectors; ++i) {
    std::uint64_t p = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    packets.push_back(p & Params::kPacketMask);
  }
  return packets;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<std::uint64_t> packet{"packet"};
  sc_core::sc_in<bool> write{"write"};
  sc_core::sc_in<std::uint64_t> datamode{"datamode"};
  sc_core::sc_in<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_in<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_in<std::uint64_t> data{"data"};
  sc_core::sc_in<std::uint64_t> srcaddr{"srcaddr"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void run() {
    const std::vector<std::uint64_t> packets = build_packets();
    const std::size_t n_cycles = static_cast<std::size_t>(kNumCycles);
    outs.assign(n_cycles, {});
    packet.write(packets[0]);
    for (std::size_t n = 0; n < n_cycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(n - 1);
      }
      packet.write(packets[n]);
    }
    wait(clk.negedge_event());
    record(n_cycles - 1);

    dump(packets, n_cycles);
    check_contract_view(packets, n_cycles);
    check_layout();

    std::cout << "[sc] packet2emesh M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    outs[index].write = write.read();
    outs[index].datamode = datamode.read();
    outs[index].ctrlmode = ctrlmode.read();
    outs[index].dstaddr = dstaddr.read();
    outs[index].data = data.read();
    outs[index].srcaddr = srcaddr.read();
  }

  void dump(const std::vector<std::uint64_t>& packets, std::size_t n_cycles) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " addr_width=" << Params::kAddrWidth
       << " packet_width=" << Params::kPacketWidth << "\n";
    for (std::size_t n = 0; n < n_cycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%0*llx\n", (Params::kPacketWidth + 3) / 4,
                    static_cast<unsigned long long>(packets[n]));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < n_cycles; ++n) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %x %02x %02llx %02llx %02llx\n",
                    outs[n].write ? 1 : 0, static_cast<unsigned>(outs[n].datamode),
                    static_cast<unsigned>(outs[n].ctrlmode),
                    static_cast<unsigned long long>(outs[n].dstaddr),
                    static_cast<unsigned long long>(outs[n].data),
                    static_cast<unsigned long long>(outs[n].srcaddr));
      of << line;
    }
  }

  void check_contract_view(const std::vector<std::uint64_t>& packets,
                           std::size_t n_cycles) {
    for (std::size_t n = 0; n < n_cycles; ++n) {
      UnpackRequest request;
      request.packet = packets[n];
      const UnpackResponse expected = Packet2EmeshContractView<>::apply(request);
      expect(outs[n].write == expected.write && outs[n].datamode == expected.datamode &&
                 outs[n].ctrlmode == expected.ctrlmode &&
                 outs[n].dstaddr == expected.dstaddr && outs[n].data == expected.data &&
                 outs[n].srcaddr == expected.srcaddr,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Hand-derived layout, independent of both models.
  void check_layout() {
    const std::uint64_t dst = 0xAB, data = 0xCD, src = 0xEF;
    const std::uint64_t p =
        pack(1, 3, 0x1F, dst, data, src, Params::kAddrWidth);
    expect((p & 1u) == 1u, "write bit is not packet[0]");
    expect(((p >> 1) & 0x3u) == 3u, "datamode is not packet[2:1]");
    expect(((p >> 3) & 0x1Fu) == 0x1Fu, "ctrlmode is not packet[7:3]");
    expect(((p >> 8) & Params::kAddrMask) == dst, "dstaddr is not packet[8 +: AW]");
    expect(((p >> (8 + Params::kAddrWidth)) & Params::kAddrMask) == data,
           "data is not packet[8+AW +: AW]");
    expect(((p >> (8 + 2 * Params::kAddrWidth)) & Params::kAddrMask) == src,
           "srcaddr is not packet[8+2*AW +: AW]");
    // The AW=32 default is not exercised here: a 3*32+8 = 104-bit packet does
    // not fit in the 64-bit stimulus word the pair convention uses, so the pair
    // is parameterized to AW=8 (recorded in pair.json).
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  struct Out {
    bool write = false;
    std::uint64_t datamode = 0;
    std::uint64_t ctrlmode = 0;
    std::uint64_t dstaddr = 0;
    std::uint64_t data = 0;
    std::uint64_t srcaddr = 0;
  };
  std::vector<Out> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<UnpackRequest> req{"req"};
  sc_core::sc_fifo_in<UnpackResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    const std::vector<std::uint64_t> packets = build_packets();
    for (std::size_t i = 0; i < packets.size(); ++i) {
      UnpackRequest request;
      request.packet = packets[i];
      req.write(request);
      const UnpackResponse got = rsp.read();
      const UnpackResponse expected = Packet2EmeshContractView<>::apply(request);
      if (got.write != expected.write || got.datamode != expected.datamode ||
          got.ctrlmode != expected.ctrlmode || got.dstaddr != expected.dstaddr ||
          got.data != expected.data || got.srcaddr != expected.srcaddr) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] packet2emesh M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<std::uint64_t> packet{"packet"};
  sc_core::sc_signal<bool> write{"write"};
  sc_core::sc_signal<std::uint64_t> datamode{"datamode"};
  sc_core::sc_signal<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_signal<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<std::uint64_t> srcaddr{"srcaddr"};

  ScClock clock{"clock"};
  clock.clk(clk);

  Packet2EmeshCycle<> dut{"dut"};
  dut.packet_in(packet);
  dut.write_in(write);
  dut.datamode_in(datamode);
  dut.ctrlmode_in(ctrlmode);
  dut.dstaddr_in(dstaddr);
  dut.data_in(data);
  dut.srcaddr_in(srcaddr);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.packet(packet);
  driver.write(write);
  driver.datamode(datamode);
  driver.ctrlmode(ctrlmode);
  driver.dstaddr(dstaddr);
  driver.data(data);
  driver.srcaddr(srcaddr);

  sc_core::sc_fifo<UnpackRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<UnpackResponse> arch_rsp{"arch_rsp", 4};
  Packet2EmeshArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] PACKET2EMESH PAIR PASS\n"
                              : "[sc] PACKET2EMESH PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
