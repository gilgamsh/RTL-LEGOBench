// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_modular_exponentiation_cosim;
  localparam integer WIDTH = 8;
  localparam integer COUNT_WIDTH = ($clog2(WIDTH+1));

  reg clk;
  reg rst;
  reg [1-1:0] start;
  reg [WIDTH-1:0] base;
  reg [WIDTH-1:0] exponent;
  reg [WIDTH-1:0] mod_val;
  wire [WIDTH-1:0] result;
  wire [1-1:0] done;

  modular_exponentiation #(
    .WIDTH(WIDTH)
  ) dut (
    .clk(clk),
    .rst(rst),
    .start(start),
    .base(base),
    .exponent(exponent),
    .mod_val(mod_val),
    .result(result),
    .done(done)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_rst;
  reg [1-1:0] s_start;
  reg [WIDTH-1:0] s_base;
  reg [WIDTH-1:0] s_exponent;
  reg [WIDTH-1:0] s_mod_val;
  reg [WIDTH-1:0] e_result;
  reg [1-1:0] e_done;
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
    rst = 1'b0;
    start = '0;
    base = '0;
    exponent = '0;
    mod_val = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h\n", s_rst, s_start, s_base, s_exponent, s_mod_val);
      if (scan != 5) break;
      rst = s_rst[0];
      start = s_start;
      base = s_base;
      exponent = s_exponent;
      mod_val = s_mod_val;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_result, e_done);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (result !== e_result ||
          done !== e_done) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(result=%h done=%h) sc(e_result=%h e_done=%h)", cycle, result, done, e_result, e_done);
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
      $display("[rtl] MODULAR_EXPONENTIATION COSIM PASS");
    end else begin
      $display("[rtl] MODULAR_EXPONENTIATION COSIM FAIL");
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
