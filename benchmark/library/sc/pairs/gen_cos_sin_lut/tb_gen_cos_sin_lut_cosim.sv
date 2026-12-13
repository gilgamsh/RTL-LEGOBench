// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_gen_cos_sin_lut_cosim;
  localparam integer NBW_ANG = 7;
  localparam integer NBW_COS = 10;

  reg [NBW_ANG-1:0] i_angle;
  wire [NBW_COS-1:0] o_cos;
  wire [NBW_COS-1:0] o_sin;

  gen_cos_sin_lut #(
    .NBW_ANG(NBW_ANG),
    .NBW_COS(NBW_COS)
  ) dut (
    .i_angle(i_angle),
    .o_cos(o_cos),
    .o_sin(o_sin)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [NBW_ANG-1:0] s_i_angle;
  reg [NBW_COS-1:0] e_o_cos;
  reg [NBW_COS-1:0] e_o_sin;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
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
      scan = $fscanf(fd_stim, "%h\n", s_i_angle);
      if (scan != 1) break;
      i_angle = s_i_angle;

      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_o_cos, e_o_sin);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_cos !== e_o_cos ||
          o_sin !== e_o_sin) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_cos=%h o_sin=%h) sc(e_o_cos=%h e_o_sin=%h)", cycle, o_cos, o_sin, e_o_cos, e_o_sin);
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
      $display("[rtl] GEN_COS_SIN_LUT COSIM PASS");
    end else begin
      $display("[rtl] GEN_COS_SIN_LUT COSIM FAIL");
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
