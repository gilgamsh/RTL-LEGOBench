// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for shift_register.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// data_out is an unpacked array of TAPS words; it is packed into one
// TAPS*DATA_WIDTH-bit word (tap 0 least-significant) so a single line per cycle
// compares every tap.
`timescale 1ns/1ps

module tb_shift_register_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam TAPS = 8;
  localparam DATA_WIDTH = 8;

  reg  clk;
  reg  arst_n;
  reg  load;
  reg  [DATA_WIDTH-1:0] new_sample;
  wire [DATA_WIDTH-1:0] data_out [0:TAPS-1];
  wire data_out_val;

  shift_register #(.TAPS(TAPS), .DATA_WIDTH(DATA_WIDTH)) dut (
    .clk(clk),
    .arst_n(arst_n),
    .load(load),
    .new_sample(new_sample),
    .data_out(data_out),
    .data_out_val(data_out_val)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  integer      j;
  reg [1023:0] hdr;
  reg [63:0]   s_arst;
  reg [63:0]   s_load;
  reg [63:0]   s_sample;
  reg [63:0]   e_packed;
  reg [63:0]   e_val;
  reg [TAPS*DATA_WIDTH-1:0] rtl_packed;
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
    arst_n = 1'b0;
    load = 1'b0;
    new_sample = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h\n", s_arst, s_load, s_sample);
      if (scan != 3) begin
        break;
      end
      arst_n = s_arst[0];
      load = s_load[0];
      new_sample = s_sample[DATA_WIDTH-1:0];

      @(posedge clk);
      #1;

      rtl_packed = '0;
      for (j = 0; j < TAPS; j = j + 1) begin
        rtl_packed = rtl_packed | ({{(64-DATA_WIDTH){1'b0}}, data_out[j]} << (DATA_WIDTH*j));
      end

      scan = $fscanf(fd_exp, "%h %d\n", e_packed, e_val);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (rtl_packed !== e_packed[TAPS*DATA_WIDTH-1:0] || data_out_val !== e_val[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(packed=%h val=%b) sc(packed=%h val=%b)",
                 cycle, rtl_packed, data_out_val, e_packed[TAPS*DATA_WIDTH-1:0], e_val[0]);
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
      $display("[rtl] SHIFT_REGISTER COSIM PASS");
    end else begin
      $display("[rtl] SHIFT_REGISTER COSIM FAIL");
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
