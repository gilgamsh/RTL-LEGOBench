// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for uart_rx.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_uart_rx_cosim;
  reg  clk;
  reg  rstn;
  reg  i_baud_clk;
  reg  i_rx_en;
  reg  [1:0] i_parity_mode;
  reg  i_frame_mode;
  reg  i_rx;
  wire [7:0] o_data;
  wire o_data_valid;
  reg  i_ready;
  wire o_rx_ready;
  wire o_break;
  wire o_parity_err;
  wire o_frame_err;

  uart_rx dut (
    .clk(clk),
    .rstn(rstn),
    .i_baud_clk(i_baud_clk),
    .i_rx_en(i_rx_en),
    .i_parity_mode(i_parity_mode),
    .i_frame_mode(i_frame_mode),
    .i_rx(i_rx),
    .o_data(o_data),
    .o_data_valid(o_data_valid),
    .i_ready(i_ready),
    .o_rx_ready(o_rx_ready),
    .o_break(o_break),
    .o_parity_err(o_parity_err),
    .o_frame_err(o_frame_err)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_baud, s_en, s_rx, s_ready, s_pmode, s_fmode;
  reg [63:0]   e_data, e_valid, e_rx_ready, e_break, e_parity, e_frame;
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
    rstn = 1'b0;
    i_baud_clk = 1'b0;
    i_rx_en = 1'b0;
    i_parity_mode = 2'b00;
    i_frame_mode = 1'b0;
    i_rx = 1'b1;
    i_ready = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %d %d %d\n", s_rst, s_baud, s_en, s_rx,
                     s_ready, s_pmode, s_fmode);
      if (scan != 7) begin
        break;
      end
      rstn = s_rst[0];
      i_baud_clk = s_baud[0];
      i_rx_en = s_en[0];
      i_rx = s_rx[0];
      i_ready = s_ready[0];
      i_parity_mode = s_pmode[1:0];
      i_frame_mode = s_fmode[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %d %d\n", e_data, e_valid, e_rx_ready,
                     e_break, e_parity, e_frame);
      if (scan != 6) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data !== e_data[7:0] || o_data_valid !== e_valid[0] ||
          o_rx_ready !== e_rx_ready[0] || o_break !== e_break[0] ||
          o_parity_err !== e_parity[0] || o_frame_err !== e_frame[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(d=%h v=%b rdy=%b brk=%b par=%b frm=%b) sc(d=%h v=%b rdy=%b brk=%b par=%b frm=%b)",
                 cycle, o_data, o_data_valid, o_rx_ready, o_break, o_parity_err,
                 o_frame_err, e_data[7:0], e_valid[0], e_rx_ready[0], e_break[0],
                 e_parity[0], e_frame[0]);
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
      $display("[rtl] UART_RX COSIM PASS");
    end else begin
      $display("[rtl] UART_RX COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #5000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
