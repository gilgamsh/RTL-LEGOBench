// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_top_phase_rotation_cosim;
  localparam integer NS_IN = 2;
  localparam integer NBW_ANG = 7;
  localparam integer NBW_COS = 10;
  localparam integer NBW_IN_DATA = 8;
  localparam integer NBW_MULT = NBW_IN_DATA+NBW_COS;
  localparam integer NBW_SUM = NBW_MULT+1;
  localparam integer NBW_OUT_DATA = NBW_SUM;

  reg clk;
  reg [NBW_IN_DATA*NS_IN-1:0] i_data_re;
  reg [NBW_IN_DATA*NS_IN-1:0] i_data_im;
  reg [NBW_ANG*NS_IN-1:0] i_angle;
  wire [NBW_OUT_DATA*NS_IN-1:0] o_data_re;
  wire [NBW_OUT_DATA*NS_IN-1:0] o_data_im;

  top_phase_rotation #(
    .NS_IN(NS_IN),
    .NBW_ANG(NBW_ANG),
    .NBW_COS(NBW_COS),
    .NBW_IN_DATA(NBW_IN_DATA)
  ) dut (
    .clk(clk),
    .i_data_re(i_data_re),
    .i_data_im(i_data_im),
    .i_angle(i_angle),
    .o_data_re(o_data_re),
    .o_data_im(o_data_im)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [NBW_IN_DATA*NS_IN-1:0] s_i_data_re;
  reg [NBW_IN_DATA*NS_IN-1:0] s_i_data_im;
  reg [NBW_ANG*NS_IN-1:0] s_i_angle;
  reg [NBW_OUT_DATA*NS_IN-1:0] e_o_data_re;
  reg [NBW_OUT_DATA*NS_IN-1:0] e_o_data_im;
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
    i_data_re = '0;
    i_data_im = '0;
    i_angle = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h\n", s_i_data_re, s_i_data_im, s_i_angle);
      if (scan != 3) break;
      i_data_re = s_i_data_re;
      i_data_im = s_i_data_im;
      i_angle = s_i_angle;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_o_data_re, e_o_data_im);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data_re !== e_o_data_re ||
          o_data_im !== e_o_data_im) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_data_re=%h o_data_im=%h) sc(e_o_data_re=%h e_o_data_im=%h)", cycle, o_data_re, o_data_im, e_o_data_re, e_o_data_im);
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
      $display("[rtl] TOP_PHASE_ROTATION COSIM PASS");
    end else begin
      $display("[rtl] TOP_PHASE_ROTATION COSIM FAIL");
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
