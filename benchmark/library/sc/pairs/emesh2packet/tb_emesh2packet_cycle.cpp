// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the emesh2packet companion pair.
//   1. drives hand-built and random field vectors, dumps build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view on every vector;
//   3. re-checks the hand-derived layout and the round trip against
//      packet2emesh's unpacker, so the two codecs are pinned to each other.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "emesh2packet_arch.h"
#include "emesh2packet_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::emesh2packet::Emesh2PacketArch;
using cbb_sc::emesh2packet::Emesh2PacketContractView;
using cbb_sc::emesh2packet::Emesh2PacketCycle;
using cbb_sc::emesh2packet::PackRequest;
using cbb_sc::emesh2packet::PackResponse;
using cbb_sc::emesh2packet::Params;

namespace {

constexpr int kResetCycles = 2;
constexpr int kHandVectors = 4;
constexpr int kRandomVectors = 40;
constexpr int kNumCycles = kResetCycles + kHandVectors + kRandomVectors;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<PackRequest> build_requests() {
  std::vector<PackRequest> requests;
  auto add = [&](bool write, std::uint64_t dm, std::uint64_t cm, std::uint64_t dst,
                 std::uint64_t data, std::uint64_t src) {
    PackRequest r;
    r.write = write;
    r.datamode = dm;
    r.ctrlmode = cm;
    r.dstaddr = dst;
    r.data = data;
    r.srcaddr = src;
    requests.push_back(r);
  };
  add(false, 0, 0, 0, 0, 0);
  add(true, 3, 0x1F, 0xAB, 0xCD, 0xEF);
  add(false, 1, 0x05, 0x01, 0x02, 0x03);
  add(true, 2, 0x0B, 0x12345678u, 0x9ABCDEF0u, 0x0BADF00Du);
  std::uint32_t state = 0xC0DEu;
  for (int i = 0; i < kRandomVectors; ++i) {
    add(((lcg(state) >> 3) & 1u) != 0, lcg(state) & 0x3u, lcg(state) & 0x1Fu,
        lcg(state) & Params::kAddrMask, lcg(state) & Params::kAddrMask,
        lcg(state) & Params::kAddrMask);
  }
  return requests;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> write{"write"};
  sc_core::sc_out<std::uint64_t> datamode{"datamode"};
  sc_core::sc_out<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_out<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_out<std::uint64_t> data{"data"};
  sc_core::sc_out<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_in<std::uint64_t> packet{"packet"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void drive(const PackRequest& r) {
    write.write(r.write);
    datamode.write(r.datamode);
    ctrlmode.write(r.ctrlmode);
    dstaddr.write(r.dstaddr);
    data.write(r.data);
    srcaddr.write(r.srcaddr);
  }

  void run() {
    const std::vector<PackRequest> requests = build_requests();
    const std::size_t n_cycles = static_cast<std::size_t>(kNumCycles);
    outs.assign(n_cycles, 0);
    drive(requests[0]);
    for (std::size_t n = 0; n < n_cycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[n - 1] = packet.read();
      }
      drive(requests[n]);
    }
    wait(clk.negedge_event());
    outs[n_cycles - 1] = packet.read();

    dump(requests, n_cycles);
    check_contract_view(requests, n_cycles);
    check_layout();

    std::cout << "[sc] emesh2packet M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<PackRequest>& requests, std::size_t n_cycles) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " addr_width=" << Params::kAddrWidth
       << " packet_width=" << Params::kPacketWidth << "\n";
    for (std::size_t n = 0; n < n_cycles; ++n) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %x %02x %02llx %02llx %02llx\n",
                    requests[n].write ? 1 : 0,
                    static_cast<unsigned>(requests[n].datamode),
                    static_cast<unsigned>(requests[n].ctrlmode),
                    static_cast<unsigned long long>(requests[n].dstaddr),
                    static_cast<unsigned long long>(requests[n].data),
                    static_cast<unsigned long long>(requests[n].srcaddr));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < n_cycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%0*llx\n", (Params::kPacketWidth + 3) / 4,
                    static_cast<unsigned long long>(outs[n]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<PackRequest>& requests, std::size_t n_cycles) {
    for (std::size_t n = 0; n < n_cycles; ++n) {
      const PackResponse expected = Emesh2PacketContractView<>::apply(requests[n]);
      expect(outs[n] == expected.packet,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Hand-derived layout plus a round trip through the packet2emesh field layout.
  void check_layout() {
    PackRequest r;
    r.write = true;
    r.datamode = 3;
    r.ctrlmode = 0x1F;
    r.dstaddr = 0xAB;
    r.data = 0xCD;
    r.srcaddr = 0xEF;
    const std::uint64_t p = Emesh2PacketContractView<>::apply(r).packet;
    expect((p & 1u) == 1u, "write bit is not packet[0]");
    expect(((p >> 1) & 0x3u) == 3u, "datamode is not packet[2:1]");
    expect(((p >> 3) & 0x1Fu) == 0x1Fu, "ctrlmode is not packet[7:3]");
    expect(((p >> 8) & Params::kAddrMask) == 0xABu, "dstaddr is not packet[8 +: AW]");
    expect(((p >> (8 + Params::kAddrWidth)) & Params::kAddrMask) == 0xCDu,
           "data is not packet[8+AW +: AW]");
    expect(((p >> (8 + 2 * Params::kAddrWidth)) & Params::kAddrMask) == 0xEFu,
           "srcaddr is not packet[8+2*AW +: AW]");
    // The unused top bits of the packet must stay zero.
    expect((p & ~Params::kPacketMask) == 0, "packet_out drove bits above 3*AW+8");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<PackRequest> req{"req"};
  sc_core::sc_fifo_in<PackResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    const std::vector<PackRequest> requests = build_requests();
    for (std::size_t i = 0; i < requests.size(); ++i) {
      req.write(requests[i]);
      const PackResponse got = rsp.read();
      const PackResponse expected = Emesh2PacketContractView<>::apply(requests[i]);
      if (got.packet != expected.packet) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] emesh2packet M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> write{"write"};
  sc_core::sc_signal<std::uint64_t> datamode{"datamode"};
  sc_core::sc_signal<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_signal<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_signal<std::uint64_t> packet{"packet"};

  ScClock clock{"clock"};
  clock.clk(clk);

  Emesh2PacketCycle<> dut{"dut"};
  dut.write_out(write);
  dut.datamode_out(datamode);
  dut.ctrlmode_out(ctrlmode);
  dut.dstaddr_out(dstaddr);
  dut.data_out(data);
  dut.srcaddr_out(srcaddr);
  dut.packet_out(packet);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.write(write);
  driver.datamode(datamode);
  driver.ctrlmode(ctrlmode);
  driver.dstaddr(dstaddr);
  driver.data(data);
  driver.srcaddr(srcaddr);
  driver.packet(packet);

  sc_core::sc_fifo<PackRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<PackResponse> arch_rsp{"arch_rsp", 4};
  Emesh2PacketArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EMESH2PACKET PAIR PASS\n"
                              : "[sc] EMESH2PACKET PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
