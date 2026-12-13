// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for edma_sec_checker. The RTL file declares module
// edma_sec_checker_edma_0008.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_edma_sec_checker_cosim;
  localparam AW = 32;

  reg  clk;
  reg  nreset;
  reg  [AW-1:0] srcaddr;
  reg  [AW-1:0] dstaddr;
  reg  [AW-1:0] secure_base;
  reg  [AW-1:0] secure_mask;
  wire violation;

  edma_sec_checker_edma_0008 #(.AW(AW)) dut (
    .clk(clk),
    .nreset(nreset),
    .srcaddr(srcaddr),
    .dstaddr(dstaddr),
    .secure_base(secure_base),
    .secure_mask(secure_mask),
    .violation(violation)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_src, s_dst, s_base, s_mask, e_viol;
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
    nreset = 1'b0;
    srcaddr = '0;
    dstaddr = '0;
    secure_base = '0;
    secure_mask = '0;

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
      scan = $fscanf(fd_stim, "%d %h %h %h %h\n", s_rst, s_src, s_dst, s_base, s_mask);
      if (scan != 5) begin
        break;
      end
      nreset = s_rst[0];
      srcaddr = s_src[AW-1:0];
      dstaddr = s_dst[AW-1:0];
      secure_base = s_base[AW-1:0];
      secure_mask = s_mask[AW-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d\n", e_viol);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (violation !== e_viol[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl=%b sc=%b", cycle, violation, e_viol[0]);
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
      $display("[rtl] EDMA_SEC_CHECKER COSIM PASS");
    end else begin
      $display("[rtl] EDMA_SEC_CHECKER COSIM FAIL");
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
