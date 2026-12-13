// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for baud_gen.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_baud_gen_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam BAUD_WIDTH = 16;

  reg  clk;
  reg  tx_rst;
  reg  rx_rst;
  reg  [BAUD_WIDTH-1:0] i_baudrate;
  reg  i_tx_en;
  reg  i_rx_en;
  reg  i_tx_ready;
  reg  i_rx_ready;
  wire o_rx_en;
  wire o_tx_baud_clk;
  wire o_rx_baud_clk;
  wire o_tx_state;
  wire o_rx_state;

  baud_gen dut (
    .clk(clk),
    .tx_rst(tx_rst),
    .rx_rst(rx_rst),
    .i_baudrate(i_baudrate),
    .i_tx_en(i_tx_en),
    .i_rx_en(i_rx_en),
    .i_tx_ready(i_tx_ready),
    .i_rx_ready(i_rx_ready),
    .o_rx_en(o_rx_en),
    .o_tx_baud_clk(o_tx_baud_clk),
    .o_rx_baud_clk(o_rx_baud_clk),
    .o_tx_state(o_tx_state),
    .o_rx_state(o_rx_state)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_tx_rst;
  reg [63:0]   s_rx_rst;
  reg [63:0]   s_baud;
  reg [63:0]   s_tx_en;
  reg [63:0]   s_rx_en;
  reg [63:0]   s_tx_rdy;
  reg [63:0]   s_rx_rdy;
  reg [63:0]   e_rx_en;
  reg [63:0]   e_tx_clk;
  reg [63:0]   e_rx_clk;
  reg [63:0]   e_tx_state;
  reg [63:0]   e_rx_state;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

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
    tx_rst = 1'b0;
    rx_rst = 1'b0;
    i_baudrate = '0;
    i_tx_en = 1'b0;
    i_rx_en = 1'b0;
    i_tx_ready = 1'b1;
    i_rx_ready = 1'b1;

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
      scan = $fscanf(fd_stim, "%d %d %h %d %d %d %d\n", s_tx_rst, s_rx_rst, s_baud,
                     s_tx_en, s_rx_en, s_tx_rdy, s_rx_rdy);
      if (scan != 7) begin
        break;
      end
      tx_rst = s_tx_rst[0];
      rx_rst = s_rx_rst[0];
      i_baudrate = s_baud[BAUD_WIDTH-1:0];
      i_tx_en = s_tx_en[0];
      i_rx_en = s_rx_en[0];
      i_tx_ready = s_tx_rdy[0];
      i_rx_ready = s_rx_rdy[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %d %d %d %d\n", e_rx_en, e_tx_clk, e_rx_clk,
                     e_tx_state, e_rx_state);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_rx_en !== e_rx_en[0] || o_tx_baud_clk !== e_tx_clk[0] ||
          o_rx_baud_clk !== e_rx_clk[0] || o_tx_state !== e_tx_state[0] ||
          o_rx_state !== e_rx_state[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(rx_en=%b txclk=%b rxclk=%b txst=%b rxst=%b) sc(%b %b %b %b %b)",
                 cycle, o_rx_en, o_tx_baud_clk, o_rx_baud_clk, o_tx_state, o_rx_state,
                 e_rx_en[0], e_tx_clk[0], e_rx_clk[0], e_tx_state[0], e_rx_state[0]);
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
      $display("[rtl] BAUD_GEN COSIM PASS");
    end else begin
      $display("[rtl] BAUD_GEN COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #500000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
