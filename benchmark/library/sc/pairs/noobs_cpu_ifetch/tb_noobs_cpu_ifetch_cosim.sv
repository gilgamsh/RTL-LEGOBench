// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for `noobs_cpu_ifetch` (module `ifetch`).
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_noobs_cpu_ifetch_cosim;
  reg        clk;
  reg        reset_;
  reg        branch;
  reg  [11:0] ret_addr;
  reg        ret_addr_en;
  reg        ifetch_en;
  reg  [7:0] inst_i;
  reg  [11:0] tgt_addr;
  wire [7:0] inst_o;
  wire       idecode_en;
  wire [11:0] inst_addr;
  wire [11:0] next_addr;

  ifetch dut (
    .clk(clk),
    .reset_(reset_),
    .branch(branch),
    .ret_addr(ret_addr),
    .ret_addr_en(ret_addr_en),
    .ifetch_en(ifetch_en),
    .inst_i(inst_i),
    .tgt_addr(tgt_addr),
    .inst_o(inst_o),
    .idecode_en(idecode_en),
    .inst_addr(inst_addr),
    .next_addr(next_addr)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_fetch;
  reg [63:0]   stim_branch;
  reg [63:0]   stim_ret_en;
  reg [63:0]   stim_inst;
  reg [63:0]   stim_tgt;
  reg [63:0]   stim_ret;
  reg [63:0]   exp_inst;
  reg [63:0]   exp_en;
  reg [63:0]   exp_inst_addr;
  reg [63:0]   exp_next_addr;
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
    reset_ = 1'b0;
    branch = 1'b0;
    ret_addr = '0;
    ret_addr_en = 1'b0;
    ifetch_en = 1'b0;
    inst_i = '0;
    tgt_addr = '0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %h %h %h\n", stim_reset, stim_fetch,
                     stim_branch, stim_ret_en, stim_inst, stim_tgt, stim_ret);
      if (scan != 7) begin
        break;
      end
      reset_ = stim_reset[0];
      ifetch_en = stim_fetch[0];
      branch = stim_branch[0];
      ret_addr_en = stim_ret_en[0];
      inst_i = stim_inst[7:0];
      tgt_addr = stim_tgt[11:0];
      ret_addr = stim_ret[11:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d %h %h\n", exp_inst, exp_en, exp_inst_addr,
                     exp_next_addr);
      if (scan != 4) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (inst_o !== exp_inst[7:0] || idecode_en !== exp_en[0] ||
          inst_addr !== exp_inst_addr[11:0] || next_addr !== exp_next_addr[11:0]) begin
        mismatches = mismatches + 1;
        if (mismatches < 6) begin
          $display("COSIM MISMATCH cycle %0d: rtl(inst=%h en=%b addr=%h next=%h) sc(inst=%h en=%b addr=%h next=%h)",
                   cycle, inst_o, idecode_en, inst_addr, next_addr, exp_inst[7:0],
                   exp_en[0], exp_inst_addr[11:0], exp_next_addr[11:0]);
        end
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
      $display("[rtl] NOOBS_CPU_IFETCH COSIM PASS");
    end else begin
      $display("[rtl] NOOBS_CPU_IFETCH COSIM FAIL");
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
