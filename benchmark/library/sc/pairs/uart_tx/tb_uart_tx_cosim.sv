// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for uart_tx.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_uart_tx_cosim;
  reg  clk;
  reg  rstn;
  reg  i_baud_clk;
  reg  [1:0] i_parity_mode;
  reg  i_frame_mode;
  reg  i_break_en;
  reg  [7:0] i_data;
  reg  i_data_valid;
  wire o_ready;
  wire o_tx;

  uart_tx dut (
    .clk(clk),
    .rstn(rstn),
    .i_baud_clk(i_baud_clk),
    .i_parity_mode(i_parity_mode),
    .i_frame_mode(i_frame_mode),
    .i_break_en(i_break_en),
    .i_data(i_data),
    .i_data_valid(i_data_valid),
    .o_ready(o_ready),
    .o_tx(o_tx)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_baud, s_pmode, s_fmode, s_break, s_data, s_valid;
  reg [63:0]   e_tx, e_ready;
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
    i_parity_mode = 2'b00;
    i_frame_mode = 1'b0;
    i_break_en = 1'b0;
    i_data = '0;
    i_data_valid = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %d %h %d\n", s_rst, s_baud, s_pmode, s_fmode,
                     s_break, s_data, s_valid);
      if (scan != 7) begin
        break;
      end
      rstn = s_rst[0];
      i_baud_clk = s_baud[0];
      i_parity_mode = s_pmode[1:0];
      i_frame_mode = s_fmode[0];
      i_break_en = s_break[0];
      i_data = s_data[7:0];
      i_data_valid = s_valid[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %d\n", e_tx, e_ready);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_tx !== e_tx[0] || o_ready !== e_ready[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(tx=%b rdy=%b) sc(tx=%b rdy=%b)",
                 cycle, o_tx, o_ready, e_tx[0], e_ready[0]);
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
      $display("[rtl] UART_TX COSIM PASS");
    end else begin
      $display("[rtl] UART_TX COSIM FAIL");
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
