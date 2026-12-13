// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_power4_cosim;
  localparam integer NBW_IN = 8;
  localparam integer NBW_OUT = NBW_IN*4;
  localparam integer NBW_SQUARE = 2*NBW_IN;
  localparam integer NBW_FOURTH = 2*NBW_SQUARE;

  reg clk;
  reg rst_async_n;
  reg [NBW_IN-1:0] i_data_i;
  reg [NBW_IN-1:0] i_data_q;
  wire [NBW_OUT-1:0] o_data_i;
  wire [NBW_OUT-1:0] o_data_q;

  power4 #(
    .NBW_IN(NBW_IN),
    .NBW_OUT(NBW_OUT)
  ) dut (
    .clk(clk),
    .rst_async_n(rst_async_n),
    .i_data_i(i_data_i),
    .i_data_q(i_data_q),
    .o_data_i(o_data_i),
    .o_data_q(o_data_q)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_rst_async_n;
  reg [NBW_IN-1:0] s_i_data_i;
  reg [NBW_IN-1:0] s_i_data_q;
  reg [NBW_OUT-1:0] e_o_data_i;
  reg [NBW_OUT-1:0] e_o_data_q;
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
    rst_async_n = 1'b0;
    i_data_i = '0;
    i_data_q = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h\n", s_rst_async_n, s_i_data_i, s_i_data_q);
      if (scan != 3) break;
      rst_async_n = s_rst_async_n[0];
      i_data_i = s_i_data_i;
      i_data_q = s_i_data_q;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_o_data_i, e_o_data_q);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data_i !== e_o_data_i ||
          o_data_q !== e_o_data_q) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_data_i=%h o_data_q=%h) sc(e_o_data_i=%h e_o_data_q=%h)", cycle, o_data_i, o_data_q, e_o_data_i, e_o_data_q);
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
      $display("[rtl] POWER4 COSIM PASS");
    end else begin
      $display("[rtl] POWER4 COSIM FAIL");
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
