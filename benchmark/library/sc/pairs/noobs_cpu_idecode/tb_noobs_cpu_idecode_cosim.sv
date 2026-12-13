// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for `noobs_cpu_idecode` (module `idecode`).
//
// The RTL instantiates `assert_never` from noobs_cpu_asserts.v, so that file is
// compiled alongside it.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_noobs_cpu_idecode_cosim;
  reg         clk;
  reg  [31:0] cycle_counter;
  reg         print_en;
  reg         reset_;
  reg         idecode_en;
  reg  [7:0]  inst_i;
  reg  [7:0]  sr;
  reg  [7:0]  cr_update;
  reg         cr_update_en;
  wire [3:0]  exec_ctrl;
  wire [1:0]  exec_src0_reg;
  wire        exec_src0_reg_rd_en;
  wire [1:0]  exec_src1_reg;
  wire        exec_src1_reg_rd_en;
  wire [1:0]  exec_dst_reg;
  wire [11:0] exec_addr;
  wire [7:0]  exec_imm_val;
  wire        exec_imm_val_vld;
  wire        decode2ifetch_en;
  wire        decode2exec_en;
  wire        decode2exec_latch_ret_addr;
  wire [11:0] tgt_addr;
  wire [2:0]  sp_msb_10_8;
  wire [7:0]  cr;

  idecode dut (
    .clk(clk),
    .cycle_counter(cycle_counter),
    .print_en(print_en),
    .reset_(reset_),
    .idecode_en(idecode_en),
    .inst_i(inst_i),
    .tgt_addr(tgt_addr),
    .exec_ctrl(exec_ctrl),
    .exec_src0_reg(exec_src0_reg),
    .exec_src0_reg_rd_en(exec_src0_reg_rd_en),
    .exec_src1_reg(exec_src1_reg),
    .exec_src1_reg_rd_en(exec_src1_reg_rd_en),
    .exec_dst_reg(exec_dst_reg),
    .exec_addr(exec_addr),
    .exec_imm_val(exec_imm_val),
    .exec_imm_val_vld(exec_imm_val_vld),
    .decode2ifetch_en(decode2ifetch_en),
    .decode2exec_en(decode2exec_en),
    .decode2exec_latch_ret_addr(decode2exec_latch_ret_addr),
    .sr(sr),
    .sp_msb_10_8(sp_msb_10_8),
    .cr(cr),
    .cr_update(cr_update),
    .cr_update_en(cr_update_en)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_idecode_en;
  reg [63:0]   stim_inst;
  reg [63:0]   stim_sr;
  reg [63:0]   stim_cr_update;
  reg [63:0]   stim_cr_update_en;
  reg [63:0]   exp_ctrl;
  reg [63:0]   exp_src0;
  reg [63:0]   exp_src0_en;
  reg [63:0]   exp_src1;
  reg [63:0]   exp_src1_en;
  reg [63:0]   exp_dst;
  reg [63:0]   exp_addr;
  reg [63:0]   exp_imm;
  reg [63:0]   exp_imm_vld;
  reg [63:0]   exp_ifetch_en;
  reg [63:0]   exp_exec_en;
  reg [63:0]   exp_latch_ret;
  reg [63:0]   exp_tgt;
  reg [63:0]   exp_sp;
  reg [63:0]   exp_cr;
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
    cycle_counter = 0;
    print_en = 1'b0;
    reset_ = 1'b0;
    idecode_en = 1'b0;
    inst_i = '0;
    sr = '0;
    cr_update = '0;
    cr_update_en = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h %h %d\n", stim_reset, stim_idecode_en,
                     stim_inst, stim_sr, stim_cr_update, stim_cr_update_en);
      if (scan != 6) begin
        break;
      end
      reset_ = stim_reset[0];
      idecode_en = stim_idecode_en[0];
      inst_i = stim_inst[7:0];
      sr = stim_sr[7:0];
      cr_update = stim_cr_update[7:0];
      cr_update_en = stim_cr_update_en[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %d %h %d %h %h %h %d %d %d %d %h %h %h\n",
                     exp_ctrl, exp_src0, exp_src0_en, exp_src1, exp_src1_en, exp_dst,
                     exp_addr, exp_imm, exp_imm_vld, exp_ifetch_en, exp_exec_en,
                     exp_latch_ret, exp_tgt, exp_sp, exp_cr);
      if (scan != 15) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (exec_ctrl !== exp_ctrl[3:0] ||
          exec_src0_reg !== exp_src0[1:0] ||
          exec_src0_reg_rd_en !== exp_src0_en[0] ||
          exec_src1_reg !== exp_src1[1:0] ||
          exec_src1_reg_rd_en !== exp_src1_en[0] ||
          exec_dst_reg !== exp_dst[1:0] ||
          exec_addr !== exp_addr[11:0] ||
          exec_imm_val !== exp_imm[7:0] ||
          exec_imm_val_vld !== exp_imm_vld[0] ||
          decode2ifetch_en !== exp_ifetch_en[0] ||
          decode2exec_en !== exp_exec_en[0] ||
          decode2exec_latch_ret_addr !== exp_latch_ret[0] ||
          tgt_addr !== exp_tgt[11:0] ||
          sp_msb_10_8 !== exp_sp[2:0] ||
          cr !== exp_cr[7:0]) begin
        mismatches = mismatches + 1;
        if (mismatches < 8) begin
          $display("COSIM MISMATCH cycle %0d: rtl(ctrl=%x s0=%x/%b s1=%x/%b dst=%x addr=%h imm=%h/%b ifetch=%b exec=%b latch=%b tgt=%h sp=%x cr=%x)",
                   cycle, exec_ctrl, exec_src0_reg, exec_src0_reg_rd_en, exec_src1_reg,
                   exec_src1_reg_rd_en, exec_dst_reg, exec_addr, exec_imm_val,
                   exec_imm_val_vld, decode2ifetch_en, decode2exec_en,
                   decode2exec_latch_ret_addr, tgt_addr, sp_msb_10_8, cr);
          $display("                         sc (ctrl=%x s0=%x/%b s1=%x/%b dst=%x addr=%h imm=%h/%b ifetch=%b exec=%b latch=%b tgt=%h sp=%x cr=%x)",
                   exp_ctrl[3:0], exp_src0[1:0], exp_src0_en[0], exp_src1[1:0],
                   exp_src1_en[0], exp_dst[1:0], exp_addr[11:0], exp_imm[7:0],
                   exp_imm_vld[0], exp_ifetch_en[0], exp_exec_en[0],
                   exp_latch_ret[0], exp_tgt[11:0], exp_sp[2:0], exp_cr[7:0]);
        end
      end
      cycle_counter = cycle_counter + 1;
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
      $display("[rtl] NOOBS_CPU_IDECODE COSIM PASS");
    end else begin
      $display("[rtl] NOOBS_CPU_IDECODE COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #5000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
