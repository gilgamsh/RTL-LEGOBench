// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for prbs_gen_check: both CHECK_MODE settings are
// instantiated side by side and driven by the same stimulus.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_prbs_gen_check_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam POLY_LENGTH = 31;
  localparam POLY_TAP = 3;
  localparam WIDTH = 16;

  reg  clk;
  reg  rst;
  reg  [WIDTH-1:0] data_in;
  wire [WIDTH-1:0] gen_out;
  wire [WIDTH-1:0] chk_out;

  prbs_gen_check #(.CHECK_MODE(0), .POLY_LENGTH(POLY_LENGTH), .POLY_TAP(POLY_TAP),
                   .WIDTH(WIDTH)) gen (
    .clk(clk), .rst(rst), .data_in(data_in), .data_out(gen_out)
  );

  prbs_gen_check #(.CHECK_MODE(1), .POLY_LENGTH(POLY_LENGTH), .POLY_TAP(POLY_TAP),
                   .WIDTH(WIDTH)) chk (
    .clk(clk), .rst(rst), .data_in(data_in), .data_out(chk_out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst;
  reg [63:0]   s_data;
  reg [63:0]   e_gen;
  reg [63:0]   e_chk;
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
    rst = 1'b0;
    data_in = '0;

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
      scan = $fscanf(fd_stim, "%d %h\n", s_rst, s_data);
      if (scan != 2) begin
        break;
      end
      rst = s_rst[0];
      data_in = s_data[WIDTH-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_gen, e_chk);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (gen_out !== e_gen[WIDTH-1:0] || chk_out !== e_chk[WIDTH-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(gen=%h chk=%h) sc(gen=%h chk=%h)",
                 cycle, gen_out, chk_out, e_gen[WIDTH-1:0], e_chk[WIDTH-1:0]);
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
      $display("[rtl] PRBS_GEN_CHECK COSIM PASS");
    end else begin
      $display("[rtl] PRBS_GEN_CHECK COSIM FAIL");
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
