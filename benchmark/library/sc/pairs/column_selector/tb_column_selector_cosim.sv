// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for the combinational `column_selector`.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_column_selector_cosim;
  localparam integer NBW_STR = 8;
  localparam integer NBW_COL = 2;
  localparam integer NS_COLS = 4;

  reg                        clk;
  reg  [NBW_COL-1:0]         i_col_sel;
  reg  [NBW_STR*NS_COLS-1:0] i_data;
  wire [NBW_STR-1:0]         o_data;

  column_selector #(
    .NBW_STR(NBW_STR),
    .NBW_COL(NBW_COL),
    .NS_COLS(NS_COLS)
  ) dut (
    .i_col_sel(i_col_sel),
    .i_data(i_data),
    .o_data(o_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_data;
  reg [63:0]   stim_sel;
  reg [63:0]   exp_data;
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
    i_data = '0;
    i_col_sel = '0;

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
      scan = $fscanf(fd_stim, "%h %h\n", stim_data, stim_sel);
      if (scan != 2) begin
        break;
      end
      i_data = stim_data[NBW_STR*NS_COLS-1:0];
      i_col_sel = stim_sel[NBW_COL-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", exp_data);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data !== exp_data[NBW_STR-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(out=%h) sc(out=%h)", cycle, o_data,
                 exp_data[NBW_STR-1:0]);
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
      $display("[rtl] COLUMN_SELECTOR COSIM PASS");
    end else begin
      $display("[rtl] COLUMN_SELECTOR COSIM FAIL");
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
