// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_edma_ctrl_cosim;
  localparam integer AW = 32;
  localparam integer PW = 3*AW+8;
  localparam integer PW_HIGH = PW-64;

  reg clk;
  reg nreset;
  reg [1-1:0] dma_en;
  reg [1-1:0] chainmode;
  reg [1-1:0] manualmode;
  reg [1-1:0] mastermode;
  reg [32-1:0] count;
  reg [16-1:0] curr_descr;
  reg [16-1:0] next_descr;
  reg [1-1:0] reg_wait_in;
  reg [1-1:0] access_in;
  reg [1-1:0] wait_in;
  reg [1-1:0] sec_violation;
  wire [1-1:0] fetch_access;
  wire [64-1:0] fetch_packet_lo;
  wire [PW_HIGH-1:0] fetch_packet_hi;
  wire [4-1:0] dma_state;
  wire [1-1:0] update;
  wire [1-1:0] update2d;
  wire [1-1:0] master_active;
  wire [PW-1:0] fetch_packet;
  assign fetch_packet_lo = fetch_packet[63:0];
  assign fetch_packet_hi = fetch_packet[PW-1:64];

  edma_ctrl_edma_0008 #(
    .AW(AW)
  ) dut (
    .clk(clk),
    .nreset(nreset),
    .dma_en(dma_en),
    .chainmode(chainmode),
    .manualmode(manualmode),
    .mastermode(mastermode),
    .count(count),
    .curr_descr(curr_descr),
    .next_descr(next_descr),
    .reg_wait_in(reg_wait_in),
    .access_in(access_in),
    .wait_in(wait_in),
    .sec_violation(sec_violation),
    .fetch_access(fetch_access),
    .dma_state(dma_state),
    .update(update),
    .update2d(update2d),
    .master_active(master_active),
    .fetch_packet(fetch_packet)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_nreset;
  reg [1-1:0] s_dma_en;
  reg [1-1:0] s_chainmode;
  reg [1-1:0] s_manualmode;
  reg [1-1:0] s_mastermode;
  reg [32-1:0] s_count;
  reg [16-1:0] s_curr_descr;
  reg [16-1:0] s_next_descr;
  reg [1-1:0] s_reg_wait_in;
  reg [1-1:0] s_access_in;
  reg [1-1:0] s_wait_in;
  reg [1-1:0] s_sec_violation;
  reg [1-1:0] e_fetch_access;
  reg [64-1:0] e_fetch_packet_lo;
  reg [PW_HIGH-1:0] e_fetch_packet_hi;
  reg [4-1:0] e_dma_state;
  reg [1-1:0] e_update;
  reg [1-1:0] e_update2d;
  reg [1-1:0] e_master_active;
  reg [2047:0] stim_file, exp_file;

  initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    nreset = 1'b0;
    dma_en = '0;
    chainmode = '0;
    manualmode = '0;
    mastermode = '0;
    count = '0;
    curr_descr = '0;
    next_descr = '0;
    reg_wait_in = '0;
    access_in = '0;
    wait_in = '0;
    sec_violation = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk);
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h %h\n", s_nreset, s_dma_en, s_chainmode, s_manualmode, s_mastermode, s_count, s_curr_descr, s_next_descr, s_reg_wait_in, s_access_in, s_wait_in, s_sec_violation);
      if (scan != 12) break;
      nreset = s_nreset[0];
      dma_en = s_dma_en;
      chainmode = s_chainmode;
      manualmode = s_manualmode;
      mastermode = s_mastermode;
      count = s_count;
      curr_descr = s_curr_descr;
      next_descr = s_next_descr;
      reg_wait_in = s_reg_wait_in;
      access_in = s_access_in;
      wait_in = s_wait_in;
      sec_violation = s_sec_violation;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h\n", e_fetch_access, e_fetch_packet_lo, e_fetch_packet_hi, e_dma_state, e_update, e_update2d, e_master_active);
      if (scan != 7) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (fetch_access !== e_fetch_access ||
          fetch_packet_lo !== e_fetch_packet_lo ||
          fetch_packet_hi !== e_fetch_packet_hi ||
          dma_state !== e_dma_state ||
          update !== e_update ||
          update2d !== e_update2d ||
          master_active !== e_master_active) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(fetch_access=%h fetch_packet_lo=%h fetch_packet_hi=%h dma_state=%h update=%h update2d=%h master_active=%h) sc(e_fetch_access=%h e_fetch_packet_lo=%h e_fetch_packet_hi=%h e_dma_state=%h e_update=%h e_update2d=%h e_master_active=%h)", cycle, fetch_access, fetch_packet_lo, fetch_packet_hi, dma_state, update, update2d, master_active, e_fetch_access, e_fetch_packet_lo, e_fetch_packet_hi, e_dma_state, e_update, e_update2d, e_master_active);
      end
      cycle = cycle + 1;
    end

    $fclose(fd_stim);
    $fclose(fd_exp);
    $display("[rtl] compared %0d cycles, %0d mismatch(es)", cycle, mismatches);
    if (cycle == 0) begin
      $display("[rtl] COSIM FAIL: no stimulus consumed");
      $fatal(1);
    end
    if (mismatches == 0) begin
      $display("[rtl] EDMA_CTRL COSIM PASS");
    end else begin
      $display("[rtl] EDMA_CTRL COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #2000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
