// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_des_enc_cosim;
  localparam integer NBW_DATA = 64;
  localparam integer NBW_KEY  = 64;

  reg                  clk;
  reg                  rst_async_n;
  reg                  i_valid;
  reg  [1:NBW_DATA]    i_data;
  reg  [1:NBW_KEY]     i_key;
  wire                 o_valid;
  wire [1:NBW_DATA]    o_data;

  des_enc #(
    .NBW_DATA(NBW_DATA),
    .NBW_KEY(NBW_KEY)
  ) dut (
    .clk(clk),
    .rst_async_n(rst_async_n),
    .i_valid(i_valid),
    .i_data(i_data),
    .i_key(i_key),
    .o_valid(o_valid),
    .o_data(o_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_valid;
  reg [63:0]   stim_data;
  reg [63:0]   stim_key;
  reg [63:0]   exp_data;
  reg [63:0]   exp_valid;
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
    rst_async_n = 1'b0;
    i_valid = 1'b0;
    i_data = '0;
    i_key = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h\n", stim_rst, stim_valid, stim_data, stim_key);
      if (scan != 4) begin
        break;
      end
      rst_async_n = stim_rst[0];
      i_valid = stim_valid[0];
      i_data = stim_data[NBW_DATA-1:0];
      i_key = stim_key[NBW_KEY-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d\n", exp_data, exp_valid);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data !== exp_data[NBW_DATA-1:0] || o_valid !== exp_valid[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(out=%h val=%b) sc(out=%h val=%b)",
                 cycle, o_data, o_valid, exp_data[NBW_DATA-1:0], exp_valid[0]);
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
      $display("[rtl] DES_ENC COSIM PASS");
    end else begin
      $display("[rtl] DES_ENC COSIM FAIL");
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
