// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_oh_mux3_cosim;
  localparam integer DW = 8;

  reg [1-1:0] sel0;
  reg [1-1:0] sel1;
  reg [1-1:0] sel2;
  reg [DW-1:0] in0;
  reg [DW-1:0] in1;
  reg [DW-1:0] in2;
  wire [DW-1:0] out;

  oh_mux3_edma_0008 #(
    .DW(DW)
  ) dut (
    .sel0(sel0),
    .sel1(sel1),
    .sel2(sel2),
    .in0(in0),
    .in1(in1),
    .in2(in2),
    .out(out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_sel0;
  reg [1-1:0] s_sel1;
  reg [1-1:0] s_sel2;
  reg [DW-1:0] s_in0;
  reg [DW-1:0] s_in1;
  reg [DW-1:0] s_in2;
  reg [DW-1:0] e_out;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    sel0 = '0;
    sel1 = '0;
    sel2 = '0;
    in0 = '0;
    in1 = '0;
    in2 = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h\n", s_sel0, s_sel1, s_sel2, s_in0, s_in1, s_in2);
      if (scan != 6) break;
      sel0 = s_sel0;
      sel1 = s_sel1;
      sel2 = s_sel2;
      in0 = s_in0;
      in1 = s_in1;
      in2 = s_in2;

      #1;

      scan = $fscanf(fd_exp, "%h\n", e_out);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (out !== e_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(out=%h) sc(e_out=%h)", cycle, out, e_out);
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
      $display("[rtl] OH_MUX3 COSIM PASS");
    end else begin
      $display("[rtl] OH_MUX3 COSIM FAIL");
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
