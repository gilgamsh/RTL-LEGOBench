// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_ctrl_endp companion pair (RTL module ctrl_endp).
//
//   1. plays the SIE role against M_P with a fully scripted stimulus (one
//      clk_gate_i pulse every 4 cycles), dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P's observed behaviour against the M_A control-transfer plan
//      (M_P: N failure(s));
//   3. independently checks the USB 2.0 contract behind M_A: the descriptor
//      tables, the request decode and the state/address commits (M_A: N).
//
// The stimulus is scripted rather than reactive so that M_A, M_P and the RTL
// co-simulation all consume exactly the same cycle stream.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_ctrl_endp_arch.h"
#include "usb_cdc_ctrl_endp_cycle.h"
#include "usb_cdc_ctrl_endp_params.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_ctrl_endp::CtrlEndpArch;
using cbb_sc::usb_cdc_ctrl_endp::CtrlEndpContractView;
using cbb_sc::usb_cdc_ctrl_endp::CtrlEndpCycle;
using cbb_sc::usb_cdc_ctrl_endp::DevState;
using cbb_sc::usb_cdc_ctrl_endp::Params;
using cbb_sc::usb_cdc_ctrl_endp::Response;
using cbb_sc::usb_cdc_ctrl_endp::SetupRequest;
using cbb_sc::usb_cdc_ctrl_endp::TransferPlan;
using cbb_sc::usb_cdc_ctrl_endp::kConfDescr;
using cbb_sc::usb_cdc_ctrl_endp::kDevDescr;
using cbb_sc::usb_cdc_ctrl_endp::kStringDescr00;
using cbb_sc::usb_cdc_ctrl_endp::kStringDescrXX;

namespace {

constexpr int kBitSamples = 4;  // one clk_gate_i pulse every 4 clk_i cycles

struct Stim {
  bool rst_n = true;
  bool bus_reset = false;
  bool gate = false;
  bool setup = false;
  bool in_req = false;
  bool in_ready = false;
  bool in_data_ack = false;
  bool out_valid = false;
  std::uint32_t out_data = 0;
  bool out_err = false;
  bool out_ready = false;
};

struct Obs {
  bool configured = false;
  bool usb_en = false;
  std::uint32_t addr = 0;
  bool stall = false;
  std::uint32_t in_data = 0;
  bool in_zlp = false;
  bool in_valid = false;
  std::uint32_t in_toggle = 0;
  std::uint32_t out_toggle = 0;
  std::uint32_t in_bulk = 0;
  std::uint32_t out_bulk = 0;
  std::uint32_t in_int = 0;
  std::uint32_t out_int = 0;
};

// What the USB 2.0 control-transfer contract says the transfer must do. These
// are hand-written from the spec and the supported-request list; M_A's plan is
// checked against them, and M_P is checked against M_A.
enum Kind { kStall = 0, kInData = 1, kNoDataStatus = 2, kOutData = 3,
            kOutErrAbort = 4, kBusReset = 5 };

struct TransferSpec {
  std::string name;
  SetupRequest req;
  int kind = kStall;
  int data_len = 0;        // IN data-stage byte count
  int out_bytes = 0;       // OUT data-stage byte count
  int addr_after = -1;     // -1 = unchanged
  int state_after = -1;    // -1 = unchanged
  int toggle_endp = -1;    // CLEAR_FEATURE endpoint
  bool toggle_in = false;
  bool toggle_all = false;
};

struct CycleMeta {
  std::size_t eop = 0;            // SETUP EOP event
  std::size_t ack = 0;            // IN data terminal ACK / ZLP status ACK
  std::size_t status = 0;         // status-stage event
  std::size_t last = 0;           // last event of the transfer
  std::vector<std::size_t> data;  // IN data-consume events
  std::vector<std::size_t> out;   // OUT data-stage events
  std::size_t abort = 0;          // out_err_i abort event
};

struct Script {
  std::vector<Stim> stim;
  std::vector<CycleMeta> meta;  // one per TransferSpec, in order
};

std::vector<TransferSpec> build_specs() {
  std::vector<TransferSpec> specs;
  auto add = [&specs](TransferSpec s) { specs.push_back(s); };
  auto in_req = [](std::uint8_t bm, std::uint8_t br, std::uint8_t v_l,
                   std::uint8_t v_h, std::uint8_t i_l, std::uint8_t i_h,
                   std::uint8_t l_l, std::uint8_t l_h) {
    SetupRequest r;
    r.bmRequestType = bm;
    r.bRequest = br;
    r.wValueL = v_l;
    r.wValueH = v_h;
    r.wIndexL = i_l;
    r.wIndexH = i_h;
    r.wLengthL = l_l;
    r.wLengthH = l_h;
    return r;
  };

  // ---- bus reset: the host resets the port before enumerating ----
  add({"bus_reset_i before enumeration", SetupRequest{}, kBusReset, 0, 0, 0,
       static_cast<int>(DevState::kDefault)});

  // ---- enumeration in the DEFAULT state ----
  add({"GET_DESCRIPTOR DEVICE", in_req(0x80, 0x06, 0x00, 0x01, 0x00, 0x00, 0x12, 0x00),
       kInData, 18});
  add({"GET_DESCRIPTOR CONFIGURATION (full)",
       in_req(0x80, 0x06, 0x00, 0x02, 0x00, 0x00, 0x8D, 0x00), kInData, 141});
  add({"GET_DESCRIPTOR CONFIGURATION (wLength=9)",
       in_req(0x80, 0x06, 0x00, 0x02, 0x00, 0x00, 0x09, 0x00), kInData, 9});
  add({"GET_DESCRIPTOR DEVICE (wLength saturated to BC_WIDTH)",
       in_req(0x80, 0x06, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01), kInData, 18});
  add({"GET_DESCRIPTOR STRING 0", in_req(0x80, 0x06, 0x00, 0x03, 0x00, 0x00, 0xFF, 0x00),
       kInData, 4});
  add({"GET_DESCRIPTOR STRING 1", in_req(0x80, 0x06, 0x01, 0x03, 0x00, 0x00, 0xFF, 0x00),
       kInData, 10});
  add({"GET_DESCRIPTOR STRING 2", in_req(0x80, 0x06, 0x02, 0x03, 0x00, 0x00, 0xFF, 0x00),
       kInData, 10});
  add({"GET_DESCRIPTOR STRING 3 (index > CHANNELS)",
       in_req(0x80, 0x06, 0x03, 0x03, 0x00, 0x00, 0xFF, 0x00), kStall});
  add({"GET_DESCRIPTOR type 4 (unsupported)",
       in_req(0x80, 0x06, 0x00, 0x04, 0x00, 0x00, 0x04, 0x00), kStall});
  add({"GET_DESCRIPTOR DEVICE wIndex=1",
       in_req(0x80, 0x06, 0x00, 0x01, 0x01, 0x00, 0x12, 0x00), kStall});
  add({"GET_CONFIGURATION in DEFAULT", in_req(0x80, 0x08, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00),
       kStall});
  add({"GET_STATUS in DEFAULT", in_req(0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00),
       kStall});

  // ---- address state ----
  add({"SET_ADDRESS 5", in_req(0x00, 0x05, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00),
       kNoDataStatus, 0, 0, 5, static_cast<int>(DevState::kAddress)});
  add({"GET_CONFIGURATION in ADDRESS",
       in_req(0x80, 0x08, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00), kInData, 1});
  add({"SET_ADDRESS 0x80 (bit 7 set)", in_req(0x00, 0x05, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00),
       kStall});

  // ---- configured state ----
  add({"SET_CONFIGURATION 1", in_req(0x00, 0x09, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00),
       kNoDataStatus, 0, 0, -1, static_cast<int>(DevState::kConfigured), -1, false,
       true});
  add({"GET_CONFIGURATION in CONFIGURED",
       in_req(0x80, 0x08, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00), kInData, 1});
  add({"GET_INTERFACE 0", in_req(0x81, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00),
       kInData, 1});
  add({"GET_INTERFACE 4 (index >= 2*CHANNELS)",
       in_req(0x81, 0x0A, 0x00, 0x00, 0x04, 0x00, 0x01, 0x00), kStall});
  add({"GET_STATUS device", in_req(0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00),
       kInData, 2});
  add({"GET_STATUS interface 3", in_req(0x81, 0x00, 0x00, 0x00, 0x03, 0x00, 0x02, 0x00),
       kInData, 2});
  add({"GET_STATUS endpoint 0x81 (IN bulk 1)",
       in_req(0x82, 0x00, 0x00, 0x00, 0x81, 0x00, 0x02, 0x00), kInData, 2});
  add({"GET_STATUS endpoint 0x85 (not a toggle endpoint)",
       in_req(0x82, 0x00, 0x00, 0x00, 0x85, 0x00, 0x02, 0x00), kStall});
  add({"GET_STATUS device wLength=3", in_req(0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00),
       kStall});
  add({"CLEAR_FEATURE ENDPOINT_HALT ep 0x81",
       in_req(0x02, 0x01, 0x00, 0x00, 0x81, 0x00, 0x00, 0x00), kNoDataStatus, 0, 0, -1, -1,
       1, true});
  add({"CLEAR_FEATURE ENDPOINT_HALT ep 0x03",
       in_req(0x02, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00), kNoDataStatus, 0, 0, -1, -1,
       3, false});
  add({"CLEAR_FEATURE ENDPOINT_HALT ep 0x85",
       in_req(0x02, 0x01, 0x00, 0x00, 0x85, 0x00, 0x00, 0x00), kStall});
  add({"CLEAR_FEATURE wValue!=0", in_req(0x02, 0x01, 0x01, 0x00, 0x81, 0x00, 0x00, 0x00),
       kStall});
  add({"ACM SET_LINE_CODING", in_req(0x21, 0x20, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00),
       kOutData, 0, 7});
  add({"ACM GET_LINE_CODING", in_req(0xA1, 0x21, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00),
       kInData, 7});
  add({"ACM SEND_BREAK", in_req(0x21, 0x23, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
       kNoDataStatus});
  add({"ACM unsupported bRequest 0x24",
       in_req(0x21, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00), kStall});
  add({"SET_LINE_CODING with out_err_i abort",
       in_req(0x21, 0x20, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00), kOutErrAbort, 0, 7});

  // ---- malformed / unsupported ----
  add({"bmRequestType bit 6 set", in_req(0x40, 0x06, 0x00, 0x01, 0x00, 0x00, 0x12, 0x00),
       kStall});
  add({"bmRequestType recipient 3", in_req(0x83, 0x06, 0x00, 0x01, 0x00, 0x00, 0x12, 0x00),
       kStall});
  add({"unsupported bRequest 0xFF", in_req(0x80, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00),
       kStall});

  // ---- parameter edges ----
  add({"SET_CONFIGURATION 0", in_req(0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
       kNoDataStatus, 0, 0, -1, static_cast<int>(DevState::kAddress), -1, false, true});
  add({"SET_CONFIGURATION 2 (value > 1)", in_req(0x00, 0x09, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00),
       kStall});
  add({"SET_CONFIGURATION 1", in_req(0x00, 0x09, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00),
       kNoDataStatus, 0, 0, -1, static_cast<int>(DevState::kConfigured), -1, false, true});
  add({"GET_DESCRIPTOR STRING 2 in CONFIGURED",
       in_req(0x80, 0x06, 0x02, 0x03, 0x00, 0x00, 0xFF, 0x00), kInData, 10});

  // ---- bus reset in the middle ----
  add({"bus_reset_i", SetupRequest{}, kBusReset, 0, 0, 0,
       static_cast<int>(DevState::kDefault)});

  add({"GET_DESCRIPTOR DEVICE after bus reset",
       in_req(0x80, 0x06, 0x00, 0x01, 0x00, 0x00, 0x12, 0x00), kInData, 18});
  add({"SET_ADDRESS 0 (returns to DEFAULT)",
       in_req(0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00), kNoDataStatus, 0, 0, 0,
       static_cast<int>(DevState::kDefault)});
  add({"GET_DESCRIPTOR STRING 0 in DEFAULT",
       in_req(0x80, 0x06, 0x00, 0x03, 0x00, 0x00, 0xFF, 0x00), kInData, 4});
  return specs;
}

class ScriptBuilder {
 public:
  explicit ScriptBuilder(Script& script) : script_(script) {}

  // Three idle cycles, then one clk_gate_i cycle carrying `inputs`.
  std::size_t event(const Stim& inputs) {
    for (int i = 0; i < kBitSamples - 1; ++i) {
      script_.stim.push_back(Stim{});
    }
    Stim s = inputs;
    s.gate = true;
    script_.stim.push_back(s);
    return script_.stim.size() - 1;
  }

 private:
  Script& script_;
};

// Plays the SIE role for one transfer and records the observable cycles.
void play_transfer(Script& script, const TransferSpec& spec) {
  ScriptBuilder b(script);
  CycleMeta meta;
  const std::uint8_t setup_bytes[8] = {spec.req.bmRequestType, spec.req.bRequest,
                                       spec.req.wValueL,      spec.req.wValueH,
                                       spec.req.wIndexL,      spec.req.wIndexH,
                                       spec.req.wLengthL,     spec.req.wLengthH};

  if (spec.kind == kBusReset) {
    Stim s;
    s.bus_reset = true;
    b.event(s);
    meta.last = b.event(s);
    meta.status = meta.last;
    meta.eop = meta.last;
    meta.ack = meta.last;
    script.meta.push_back(meta);
    return;
  }

  // SETUP token EOP: enters ST_SETUP (setup_i high, no data byte).
  Stim token;
  token.setup = true;
  token.out_ready = true;
  b.event(token);

  // Eight SETUP data bytes.
  for (int i = 0; i < 8; ++i) {
    Stim s;
    s.out_valid = true;
    s.out_ready = true;
    s.out_data = setup_bytes[i];
    b.event(s);
  }

  // SETUP EOP: out_valid_i low -> the data/status stage is chosen.
  Stim eop;
  eop.out_ready = true;
  meta.eop = b.event(eop);

  switch (spec.kind) {
    case kStall:
      meta.last = meta.eop;
      break;

    case kInData: {
      // n data handshakes (in_ready_i), then the terminal ACK.
      for (int i = 0; i < spec.data_len; ++i) {
        Stim s;
        s.in_ready = true;
        meta.data.push_back(b.event(s));
      }
      Stim ack;
      ack.in_ready = true;
      ack.in_data_ack = true;
      meta.ack = b.event(ack);
      // Control Read Status Stage: an OUT packet with no data (EOP).
      Stim status;
      status.out_ready = true;
      meta.status = b.event(status);
      meta.last = meta.status;
      break;
    }

    case kNoDataStatus: {
      // No-data: the IN token moves PRE_IN_STATUS -> IN_STATUS, then the ZLP
      // status stage is consumed and ACKed.
      Stim status;
      status.in_ready = true;
      status.in_req = true;
      meta.status = b.event(status);
      Stim ack;
      ack.in_ready = true;
      ack.in_data_ack = true;
      meta.ack = b.event(ack);
      meta.last = meta.ack;
      break;
    }

    case kOutData:
    case kOutErrAbort: {
      for (int i = 0; i < spec.out_bytes; ++i) {
        Stim s;
        s.out_valid = true;
        s.out_ready = true;
        s.out_data = 0x5A + i;
        meta.out.push_back(b.event(s));
      }
      if (spec.kind == kOutErrAbort) {
        Stim err;
        err.out_ready = true;
        err.out_err = true;
        meta.abort = b.event(err);
        meta.status = meta.abort;
        meta.ack = meta.abort;
        meta.last = meta.abort;
        break;
      }
      // Control Write Status Stage: the IN token ends the data stage, then the
      // ZLP status stage is consumed and ACKed.
      Stim status;
      status.in_ready = true;
      status.in_req = true;
      meta.status = b.event(status);
      Stim ack;
      ack.in_ready = true;
      ack.in_data_ack = true;
      meta.ack = b.event(ack);
      meta.last = meta.ack;
      break;
    }

    default:
      meta.last = meta.eop;
      break;
  }
  script.meta.push_back(meta);
}

Script build_script(const std::vector<TransferSpec>& specs) {
  Script script;
  // Reset phase: rstn_i low, with clk_gate_i pulsing.
  for (int i = 0; i < 2 * kBitSamples; ++i) {
    Stim s;
    s.rst_n = false;
    s.gate = (i % kBitSamples) == (kBitSamples - 1);
    script.stim.push_back(s);
  }
  for (const TransferSpec& spec : specs) {
    play_transfer(script, spec);
  }
  // Let the last transfer settle.
  for (int i = 0; i < kBitSamples; ++i) {
    script.stim.push_back(Stim{});
  }
  return script;
}

}  // namespace

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> bus_reset{"bus_reset"};
  sc_core::sc_out<bool> gate{"gate"};
  sc_core::sc_out<bool> setup{"setup"};
  sc_core::sc_out<bool> in_req{"in_req"};
  sc_core::sc_out<bool> in_ready{"in_ready"};
  sc_core::sc_out<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_out<bool> out_valid{"out_valid"};
  sc_core::sc_out<std::uint32_t> out_data{"out_data"};
  sc_core::sc_out<bool> out_err{"out_err"};
  sc_core::sc_out<bool> out_ready{"out_ready"};

  sc_core::sc_in<bool> configured{"configured"};
  sc_core::sc_in<bool> usb_en{"usb_en"};
  sc_core::sc_in<std::uint32_t> addr{"addr"};
  sc_core::sc_in<bool> stall{"stall"};
  sc_core::sc_in<std::uint32_t> in_data{"in_data"};
  sc_core::sc_in<bool> in_zlp{"in_zlp"};
  sc_core::sc_in<bool> in_valid{"in_valid"};
  sc_core::sc_in<std::uint32_t> in_toggle{"in_toggle"};
  sc_core::sc_in<std::uint32_t> out_toggle{"out_toggle"};
  sc_core::sc_in<std::uint32_t> in_bulk_endps{"in_bulk_endps"};
  sc_core::sc_in<std::uint32_t> out_bulk_endps{"out_bulk_endps"};
  sc_core::sc_in<std::uint32_t> in_int_endps{"in_int_endps"};
  sc_core::sc_in<std::uint32_t> out_int_endps{"out_int_endps"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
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
    bus_reset.write(s.bus_reset);
    gate.write(s.gate);
    setup.write(s.setup);
    in_req.write(s.in_req);
    in_ready.write(s.in_ready);
    in_data_ack.write(s.in_data_ack);
    out_valid.write(s.out_valid);
    out_data.write(s.out_data);
    out_err.write(s.out_err);
    out_ready.write(s.out_ready);
  }

  Obs read_obs() const {
    Obs o;
    o.configured = configured.read();
    o.usb_en = usb_en.read();
    o.addr = addr.read() & 0x7Fu;
    o.stall = stall.read();
    o.in_data = in_data.read() & 0xFFu;
    o.in_zlp = in_zlp.read();
    o.in_valid = in_valid.read();
    o.in_toggle = in_toggle.read() & 0xFFFFu;
    o.out_toggle = out_toggle.read() & 0xFFFFu;
    o.in_bulk = in_bulk_endps.read() & 0xFFFFu;
    o.out_bulk = out_bulk_endps.read() & 0xFFFFu;
    o.in_int = in_int_endps.read() & 0xFFFFu;
    o.out_int = out_int_endps.read() & 0xFFFFu;
    return o;
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  void run() {
    const std::vector<TransferSpec> specs = build_specs();
    const Script script = build_script(specs);
    std::vector<Obs> obs;
    obs.reserve(script.stim.size());

    // Drive stim[0] before the first posedge, then sample at the negedge that
    // follows each commit posedge: obs[k] is the DUT's answer to stim[k].
    drive(script.stim[0]);
    for (std::size_t k = 0; k < script.stim.size(); ++k) {
      wait(clk.negedge_event());
      obs.push_back(read_obs());
      if (k + 1 < script.stim.size()) {
        drive(script.stim[k + 1]);
      }
    }

    dump(script.stim, obs);
    check(script, obs, specs);

    std::cout << "[sc] usb_cdc_ctrl_endp M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim, const std::vector<Obs>& obs) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[160];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d %d %d %d %02x %d %d\n",
                    s.rst_n ? 1 : 0, s.bus_reset ? 1 : 0, s.gate ? 1 : 0,
                    s.setup ? 1 : 0, s.in_req ? 1 : 0, s.in_ready ? 1 : 0,
                    s.in_data_ack ? 1 : 0, s.out_valid ? 1 : 0,
                    static_cast<unsigned>(s.out_data & 0xFF), s.out_err ? 1 : 0,
                    s.out_ready ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << obs.size() << "\n";
    for (const Obs& o : obs) {
      char line[200];
      std::snprintf(line, sizeof(line),
                    "%d %d %02x %d %02x %d %d %04x %04x %04x %04x %04x %04x\n",
                    o.configured ? 1 : 0, o.usb_en ? 1 : 0,
                    static_cast<unsigned>(o.addr), o.stall ? 1 : 0,
                    static_cast<unsigned>(o.in_data), o.in_zlp ? 1 : 0,
                    o.in_valid ? 1 : 0, static_cast<unsigned>(o.in_toggle),
                    static_cast<unsigned>(o.out_toggle),
                    static_cast<unsigned>(o.in_bulk),
                    static_cast<unsigned>(o.out_bulk),
                    static_cast<unsigned>(o.in_int),
                    static_cast<unsigned>(o.out_int));
      of << line;
    }
  }

  // M_P against M_A: the model's plan is what the RTL must have done.
  void check(const Script& script, const std::vector<Obs>& obs,
             const std::vector<TransferSpec>& specs) {
    CtrlEndpContractView view;
    view.reset();
    for (std::size_t t = 0; t < specs.size(); ++t) {
      const TransferSpec& spec = specs[t];
      const CycleMeta& m = script.meta[t];
      if (spec.kind == kBusReset) {
        view.bus_reset();
        continue;
      }
      const TransferPlan plan = view.decode(spec.req);
      check_transfer(spec, m, obs, plan);
      view.apply(plan);
    }
  }

  void check_transfer(const TransferSpec& spec, const CycleMeta& m,
                      const std::vector<Obs>& obs, const TransferPlan& plan) {
    const std::string tag = spec.name + ": ";
    if (spec.kind == kStall) {
      expect(plan.response == Response::kStall, tag + "M_A did not plan a stall");
      expect(obs[m.eop].stall, tag + "stall_o not asserted after the SETUP EOP");
    }
    if (spec.kind == kInData) {
      const std::size_t n = plan.data.size();
      expect(static_cast<int>(n) == spec.data_len, tag + "M_A data length");
      // The byte presented at the EOP sample is data[0]; each later sample is
      // one handshake ahead, so the samples cover the whole payload.
      if (n > 0) {
        expect(obs[m.eop].in_valid, tag + "in_valid_o low at the first IN byte");
        expect(obs[m.eop].in_data == plan.data[0], tag + "IN byte 0");
      }
      for (std::size_t i = 1; i < n; ++i) {
        const Obs& o = obs[m.data[i - 1]];
        expect(o.in_valid, tag + "in_valid_o low at IN byte " + std::to_string(i));
        expect(o.in_data == plan.data[i], tag + "IN byte " + std::to_string(i));
      }
      if (n > 0) {
        expect(!obs[m.data[n - 1]].in_valid,
               tag + "in_valid_o still high at the terminal byte count");
      }
      expect(!obs[m.ack].in_valid, tag + "in_valid_o high after the terminal ACK");
      expect(!obs[m.status].in_valid,
             tag + "in_valid_o high during the OUT status stage");
      expect(!obs[m.last].stall, tag + "stall_o asserted after the status stage");
    }
    if (spec.kind == kNoDataStatus || spec.kind == kOutData) {
      expect(plan.response == (spec.kind == kNoDataStatus ? Response::kNoDataStatus
                                                          : Response::kOutData),
             tag + "M_A response");
      expect(obs[m.status].in_valid && obs[m.status].in_zlp,
             tag + "status stage did not present the IN ZLP");
      expect(!obs[m.ack].in_valid, tag + "in_valid_o high after the status ACK");
      expect(!obs[m.last].stall, tag + "stall_o asserted after the status stage");
    }
    if (spec.kind == kOutErrAbort) {
      expect(obs[m.abort].in_valid == false, tag + "in_valid_o during the OUT data stage");
      expect(!obs[m.last].stall, tag + "stall_o asserted after the OUT abort");
      for (std::size_t c : m.out) {
        expect(!obs[c].in_valid, tag + "in_valid_o high during the OUT data stage");
      }
    }
    if (spec.kind == kBusReset) {
      expect(!obs[m.last].configured, tag + "configured_o after bus_reset_i");
      expect(obs[m.last].usb_en, tag + "usb_en_o after bus_reset_i");
      expect(obs[m.last].addr == 0, tag + "addr_o after bus_reset_i");
      expect(!obs[m.last].stall, tag + "stall_o after bus_reset_i");
      expect(!obs[m.last].in_valid, tag + "in_valid_o after bus_reset_i");
      return;
    }

    // Commits observed at the end of the transfer.
    if (plan.addr_after >= 0) {
      expect(obs[m.last].addr == static_cast<std::uint32_t>(plan.addr_after),
             tag + "addr_o after the transfer");
    }
    if (plan.state_after >= 0) {
      expect(obs[m.last].configured ==
                 (plan.state_after == static_cast<int>(DevState::kConfigured)),
             tag + "configured_o after the transfer");
    }
    if (plan.toggle_endp >= 0) {
      const std::uint32_t mask = 1u << plan.toggle_endp;
      if (plan.toggle_in) {
        expect((obs[m.status].in_toggle & mask) != 0,
               tag + "in_toggle_reset_o not pulsed for the endpoint");
        expect(obs[m.status].out_toggle == 0,
               tag + "out_toggle_reset_o pulsed for an IN endpoint");
      } else {
        expect((obs[m.status].out_toggle & mask) != 0,
               tag + "out_toggle_reset_o not pulsed for the endpoint");
        expect(obs[m.status].in_toggle == 0,
               tag + "in_toggle_reset_o pulsed for an OUT endpoint");
      }
    }
    if (plan.toggle_all) {
      expect(obs[m.status].in_toggle == 0xFFFF && obs[m.status].out_toggle == 0xFFFF,
             tag + "SET_CONFIGURATION did not reset every data toggle");
    }
  }
};

// M_A side: the USB 2.0 contract itself.
SC_MODULE(ArchCheck) {
  int failures = 0;
  DoneFlags* done = nullptr;
  sc_core::sc_event* done_event = nullptr;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL (M_A): " << what << "\n";
    }
  }

  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    check_device_descriptor();
    check_configuration_descriptor();
    check_string_descriptors();
    check_plans();
    std::cout << "[sc] usb_cdc_ctrl_endp M_A: " << failures << " failure(s)\n";
    done->arch = true;
    done_event->notify();
  }

  void check_device_descriptor() {
    expect(kDevDescr.size() == 18, "DEVICE descriptor length");
    expect(kDevDescr[0] == 18 && kDevDescr[1] == 0x01, "DEVICE bLength/bDescriptorType");
    expect(kDevDescr[2] == 0x00 && kDevDescr[3] == 0x02, "DEVICE bcdUSB = 0x0200");
    expect(kDevDescr[4] == (Params::kChannels > 1 ? 0xEF : 0x02),
           "DEVICE bDeviceClass");
    expect(kDevDescr[5] == (Params::kChannels > 1 ? 0x02 : 0x00),
           "DEVICE bDeviceSubClass");
    expect(kDevDescr[6] == (Params::kChannels > 1 ? 0x01 : 0x00),
           "DEVICE bDeviceProtocol");
    expect(kDevDescr[7] == Params::kCtrlMaxPacketSize, "DEVICE bMaxPacketSize0");
    expect(kDevDescr[8] == (Params::kVendorId & 0xFF) &&
               kDevDescr[9] == ((Params::kVendorId >> 8) & 0xFF),
           "DEVICE idVendor is little-endian");
    expect(kDevDescr[10] == (Params::kProductId & 0xFF) &&
               kDevDescr[11] == ((Params::kProductId >> 8) & 0xFF),
           "DEVICE idProduct is little-endian");
    expect(kDevDescr[12] == 0x10 && kDevDescr[13] == 0x01, "DEVICE bcdDevice");
    expect(kDevDescr[14] == 0 && kDevDescr[15] == 0 && kDevDescr[16] == 0,
           "DEVICE string indices");
    expect(kDevDescr[17] == 1, "DEVICE bNumConfigurations");
  }

  // Walk the CONFIGURATION descriptor the way a host enumerator would.
  void check_configuration_descriptor() {
    const auto& c = kConfDescr;
    expect(c.size() == static_cast<std::size_t>(Params::kCdl),
           "CONFIGURATION wTotalLength vs table size");
    expect(c[0] == 9 && c[1] == 0x02, "CONFIGURATION bLength/bDescriptorType");
    expect(c[2] == (Params::kCdl & 0xFF) && c[3] == ((Params::kCdl >> 8) & 0xFF),
           "CONFIGURATION wTotalLength is little-endian");
    expect(c[4] == 2 * Params::kChannels, "CONFIGURATION bNumInterfaces");
    expect(c[5] == 1, "CONFIGURATION bConfigurationValue");
    expect(c[7] == 0x80 && c[8] == 0x32, "CONFIGURATION bmAttributes/bMaxPower");

    int interfaces = 0;
    int endpoints = 0;
    std::size_t i = 0;
    while (i < c.size()) {
      const int len = c[i];
      const int type = i + 1 < c.size() ? c[i + 1] : -1;
      expect(len >= 2, "descriptor bLength >= 2 at offset " + std::to_string(i));
      if (len < 2 || i + len > c.size()) {
        expect(false, "descriptor walk overruns at offset " + std::to_string(i));
        return;
      }
      switch (type) {
        case 0x02:  // CONFIGURATION (offset 0 only)
          expect(i == 0, "CONFIGURATION descriptor is first");
          expect(len == 9, "CONFIGURATION bLength");
          break;
        case 0x04: {  // INTERFACE
          expect(len == 9, "INTERFACE bLength");
          const int number = c[i + 2];
          expect(number == interfaces,
                 "INTERFACE numbering is contiguous (got " + std::to_string(number) +
                     ")");
          const int num_endpoints = c[i + 4];
          const int klass = c[i + 5];
          const int subclass = c[i + 6];
          const int protocol = c[i + 7];
          const int istring = c[i + 8];
          if (number % 2 == 0) {
            expect(klass == 0x02 && subclass == 0x02 && protocol == 0x01,
                   "CDC control interface class/subclass/protocol");
            expect(num_endpoints == 1, "CDC control interface endpoint count");
            expect(istring == number / 2 + 1,
                   "CDC control interface iInterface = string index");
          } else {
            expect(klass == 0x0A && num_endpoints == 2,
                   "CDC data interface class/endpoint count");
            expect(istring == 0, "CDC data interface has no string");
          }
          ++interfaces;
          break;
        }
        case 0x05: {  // ENDPOINT
          expect(len == 7, "ENDPOINT bLength");
          const int attributes = c[i + 3];
          const int address = c[i + 2];
          const int mps = c[i + 4];
          if ((attributes & 3) == 2) {  // bulk
            expect(mps == ((address & 0x80) ? Params::kInBulkMaxPacketSize
                                            : Params::kOutBulkMaxPacketSize),
                   "bulk endpoint wMaxPacketSize");
          } else if ((attributes & 3) == 3) {  // interrupt
            expect(mps == 8, "interrupt endpoint wMaxPacketSize");
          } else {
            expect(false, "endpoint transfer type");
          }
          ++endpoints;
          break;
        }
        case 0x0B:  // INTERFACE ASSOCIATION
          expect(len == 8, "IAD bLength");
          expect(c[i + 4] == 2, "IAD bInterfaceCount");
          break;
        case 0x24:  // CS_INTERFACE
          expect(len == 4 || len == 5, "CS_INTERFACE bFunctionLength");
          expect(c[i + 2] <= 6, "CS_INTERFACE bDescriptorSubtype");
          break;
        default:
          expect(false, "unexpected descriptor type " + std::to_string(type));
          break;
      }
      i += static_cast<std::size_t>(len);
    }
    expect(i == c.size(), "descriptor walk lands exactly on wTotalLength");
    expect(interfaces == 2 * Params::kChannels, "interface count");
  }

  void check_string_descriptors() {
    expect(kStringDescr00.size() == 4, "STRING 0 length");
    expect(kStringDescr00[0] == 4 && kStringDescr00[1] == 0x03, "STRING 0 header");
    expect(kStringDescr00[2] == 0x09 && kStringDescr00[3] == 0x04,
           "STRING 0 wLANGID = 0x0409");
    expect(kStringDescrXX.size() == static_cast<std::size_t>(Params::kSdl),
           "STRING XX length");
    expect(kStringDescrXX[0] == Params::kSdl && kStringDescrXX[1] == 0x03,
           "STRING XX header");
    const char* expected = "CDC0";
    for (int i = 0; i < 4; ++i) {
      expect(kStringDescrXX[2 + 2 * i] == static_cast<std::uint8_t>(expected[i]),
             "STRING XX is UTF-16LE \"CDC0\"");
      expect(kStringDescrXX[3 + 2 * i] == 0, "STRING XX UTF-16 high byte");
    }
  }

  // The hand-written contract expectations versus M_A's plan.
  void check_plans() {
    CtrlEndpContractView view;
    view.reset();
    for (const TransferSpec& spec : build_specs()) {
      if (spec.kind == kBusReset) {
        view.bus_reset();
        continue;
      }
      const TransferPlan plan = view.decode(spec.req);
      const std::string tag = spec.name + ": ";
      switch (spec.kind) {
        case kStall:
          expect(plan.response == Response::kStall, tag + "expected a stall");
          break;
        case kInData:
          expect(plan.response == Response::kInData, tag + "expected an IN data stage");
          expect(static_cast<int>(plan.data.size()) == spec.data_len,
                 tag + "expected " + std::to_string(spec.data_len) + " data bytes");
          break;
        case kNoDataStatus:
          expect(plan.response == Response::kNoDataStatus, tag + "expected a no-data status");
          break;
        case kOutData:
        case kOutErrAbort:
          expect(plan.response == Response::kOutData, tag + "expected an OUT data stage");
          break;
        default:
          break;
      }
      expect(plan.addr_after == spec.addr_after, tag + "expected addr_o commit");
      expect(plan.state_after == spec.state_after, tag + "expected device-state commit");
      expect(plan.toggle_endp == spec.toggle_endp, tag + "expected toggle-reset endpoint");
      expect(plan.toggle_in == spec.toggle_in, tag + "expected toggle-reset direction");
      expect(plan.toggle_all == spec.toggle_all, tag + "expected a full toggle reset");
      view.apply(plan);
    }
  }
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

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> bus_reset{"bus_reset"};
  sc_core::sc_signal<bool> gate{"gate"};
  sc_core::sc_signal<bool> setup{"setup"};
  sc_core::sc_signal<bool> in_req{"in_req"};
  sc_core::sc_signal<bool> in_ready{"in_ready"};
  sc_core::sc_signal<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_signal<bool> out_valid{"out_valid"};
  sc_core::sc_signal<std::uint32_t> out_data{"out_data"};
  sc_core::sc_signal<bool> out_err{"out_err"};
  sc_core::sc_signal<bool> out_ready{"out_ready"};
  sc_core::sc_signal<bool> configured{"configured"};
  sc_core::sc_signal<bool> usb_en{"usb_en"};
  sc_core::sc_signal<std::uint32_t> addr{"addr"};
  sc_core::sc_signal<bool> stall{"stall"};
  sc_core::sc_signal<std::uint32_t> in_bulk_endps_o{"in_bulk_endps_o"};
  sc_core::sc_signal<std::uint32_t> out_bulk_endps_o{"out_bulk_endps_o"};
  sc_core::sc_signal<std::uint32_t> in_int_endps_o{"in_int_endps_o"};
  sc_core::sc_signal<std::uint32_t> out_int_endps_o{"out_int_endps_o"};
  sc_core::sc_signal<std::uint32_t> in_toggle{"in_toggle"};
  sc_core::sc_signal<std::uint32_t> out_toggle{"out_toggle"};
  sc_core::sc_signal<std::uint32_t> in_data{"in_data"};
  sc_core::sc_signal<bool> in_zlp{"in_zlp"};
  sc_core::sc_signal<bool> in_valid{"in_valid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  CtrlEndpCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.clk_gate(gate);
  dut.bus_reset(bus_reset);
  dut.configured_o(configured);
  dut.usb_en_o(usb_en);
  dut.addr_o(addr);
  dut.stall_o(stall);
  dut.in_bulk_endps_o(in_bulk_endps_o);
  dut.out_bulk_endps_o(out_bulk_endps_o);
  dut.in_int_endps_o(in_int_endps_o);
  dut.out_int_endps_o(out_int_endps_o);
  dut.out_toggle_reset_o(out_toggle);
  dut.in_toggle_reset_o(in_toggle);
  dut.in_data_o(in_data);
  dut.in_zlp_o(in_zlp);
  dut.in_valid_o(in_valid);
  dut.in_req_i(in_req);
  dut.in_ready_i(in_ready);
  dut.setup_i(setup);
  dut.in_data_ack_i(in_data_ack);
  dut.out_data_i(out_data);
  dut.out_valid_i(out_valid);
  dut.out_err_i(out_err);
  dut.out_ready_i(out_ready);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.bus_reset(bus_reset);
  driver.gate(gate);
  driver.setup(setup);
  driver.in_req(in_req);
  driver.in_ready(in_ready);
  driver.in_data_ack(in_data_ack);
  driver.out_valid(out_valid);
  driver.out_data(out_data);
  driver.out_err(out_err);
  driver.out_ready(out_ready);
  driver.configured(configured);
  driver.usb_en(usb_en);
  driver.addr(addr);
  driver.stall(stall);
  driver.in_data(in_data);
  driver.in_zlp(in_zlp);
  driver.in_valid(in_valid);
  driver.in_toggle(in_toggle);
  driver.out_toggle(out_toggle);
  driver.in_bulk_endps(in_bulk_endps_o);
  driver.out_bulk_endps(out_bulk_endps_o);
  driver.in_int_endps(in_int_endps_o);
  driver.out_int_endps(out_int_endps_o);

  CtrlEndpArch arch{"arch"};
  ArchCheck arch_check{"arch_check"};
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] USB_CDC_CTRL_ENDP PAIR PASS\n"
                              : "[sc] USB_CDC_CTRL_ENDP PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
