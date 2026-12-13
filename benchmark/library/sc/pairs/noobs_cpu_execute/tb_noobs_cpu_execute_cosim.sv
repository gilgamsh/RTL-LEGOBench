// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_noobs_cpu_execute_cosim;
  localparam integer DATA_WIDTH = 8;
  localparam integer ADDR_WIDTH = 12;
  localparam integer EXEC_NOP = 0;
  localparam integer ALU_ADD = 1;
  localparam integer ALU_SUB = 2;
  localparam integer ALU_AND = 3;
  localparam integer ALU_OR = 4;
  localparam integer ALU_XOR = 5;
  localparam integer MEM_RD = 6;
  localparam integer MEM_WR = 7;
  localparam integer OP_JMP = 8;
  localparam integer OP_CALL = 9;
  localparam integer OP_RET = 10;

  reg clk;
  reg reset_;
  reg [32-1:0] cycle_counter;
  reg [1-1:0] print_en;
  reg [1-1:0] latch_ret_addr;
  reg [3-1:0] sp_msb_10_8;
  reg [DATA_WIDTH-1:0] reg0;
  reg [DATA_WIDTH-1:0] reg1;
  reg [DATA_WIDTH-1:0] reg2;
  reg [DATA_WIDTH-1:0] reg3;
  reg [DATA_WIDTH-1:0] cr;
  reg [ADDR_WIDTH-1:0] next_addr;
  reg [1-1:0] execute_en;
  reg [DATA_WIDTH-1:0] reg_src0_data;
  reg [DATA_WIDTH-1:0] reg_src1_data;
  reg [DATA_WIDTH-1:0] imm_data;
  reg [1-1:0] imm_data_vld;
  reg [2-1:0] dst_reg;
  reg [ADDR_WIDTH-1:0] dst_addr;
  reg [4-1:0] exec_ctrl;
  reg [DATA_WIDTH-1:0] d_mem_data_in;
  wire [DATA_WIDTH-1:0] cr_update;
  wire [1-1:0] cr_update_en;
  wire [DATA_WIDTH-1:0] reg_wr_data;
  wire [2-1:0] reg_wr_sel;
  wire [1-1:0] reg_wr_en;
  wire [ADDR_WIDTH-1:0] d_mem_addr;
  wire [DATA_WIDTH-1:0] d_mem_data_out;
  wire [1-1:0] d_mem_en;
  wire [1-1:0] d_mem_rd;
  wire [1-1:0] d_mem_wr;
  wire [1-1:0] pc_branch;
  wire [ADDR_WIDTH-1:0] ret_addr;
  wire [1-1:0] ret_addr_en;
  wire [DATA_WIDTH-1:0] status_reg;

  execute #(

  ) dut (
    .clk(clk),
    .reset_(reset_),
    .cycle_counter(cycle_counter),
    .print_en(print_en),
    .latch_ret_addr(latch_ret_addr),
    .sp_msb_10_8(sp_msb_10_8),
    .reg0(reg0),
    .reg1(reg1),
    .reg2(reg2),
    .reg3(reg3),
    .cr(cr),
    .next_addr(next_addr),
    .execute_en(execute_en),
    .reg_src0_data(reg_src0_data),
    .reg_src1_data(reg_src1_data),
    .imm_data(imm_data),
    .imm_data_vld(imm_data_vld),
    .dst_reg(dst_reg),
    .dst_addr(dst_addr),
    .exec_ctrl(exec_ctrl),
    .d_mem_data_in(d_mem_data_in),
    .cr_update(cr_update),
    .cr_update_en(cr_update_en),
    .reg_wr_data(reg_wr_data),
    .reg_wr_sel(reg_wr_sel),
    .reg_wr_en(reg_wr_en),
    .d_mem_addr(d_mem_addr),
    .d_mem_data_out(d_mem_data_out),
    .d_mem_en(d_mem_en),
    .d_mem_rd(d_mem_rd),
    .d_mem_wr(d_mem_wr),
    .pc_branch(pc_branch),
    .ret_addr(ret_addr),
    .ret_addr_en(ret_addr_en),
    .status_reg(status_reg)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_reset_;
  reg [32-1:0] s_cycle_counter;
  reg [1-1:0] s_print_en;
  reg [1-1:0] s_latch_ret_addr;
  reg [3-1:0] s_sp_msb_10_8;
  reg [DATA_WIDTH-1:0] s_reg0;
  reg [DATA_WIDTH-1:0] s_reg1;
  reg [DATA_WIDTH-1:0] s_reg2;
  reg [DATA_WIDTH-1:0] s_reg3;
  reg [DATA_WIDTH-1:0] s_cr;
  reg [ADDR_WIDTH-1:0] s_next_addr;
  reg [1-1:0] s_execute_en;
  reg [DATA_WIDTH-1:0] s_reg_src0_data;
  reg [DATA_WIDTH-1:0] s_reg_src1_data;
  reg [DATA_WIDTH-1:0] s_imm_data;
  reg [1-1:0] s_imm_data_vld;
  reg [2-1:0] s_dst_reg;
  reg [ADDR_WIDTH-1:0] s_dst_addr;
  reg [4-1:0] s_exec_ctrl;
  reg [DATA_WIDTH-1:0] s_d_mem_data_in;
  reg [DATA_WIDTH-1:0] e_cr_update;
  reg [1-1:0] e_cr_update_en;
  reg [DATA_WIDTH-1:0] e_reg_wr_data;
  reg [2-1:0] e_reg_wr_sel;
  reg [1-1:0] e_reg_wr_en;
  reg [ADDR_WIDTH-1:0] e_d_mem_addr;
  reg [DATA_WIDTH-1:0] e_d_mem_data_out;
  reg [1-1:0] e_d_mem_en;
  reg [1-1:0] e_d_mem_rd;
  reg [1-1:0] e_d_mem_wr;
  reg [1-1:0] e_pc_branch;
  reg [ADDR_WIDTH-1:0] e_ret_addr;
  reg [1-1:0] e_ret_addr_en;
  reg [DATA_WIDTH-1:0] e_status_reg;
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
    reset_ = 1'b0;
    cycle_counter = '0;
    print_en = '0;
    latch_ret_addr = '0;
    sp_msb_10_8 = '0;
    reg0 = '0;
    reg1 = '0;
    reg2 = '0;
    reg3 = '0;
    cr = '0;
    next_addr = '0;
    execute_en = '0;
    reg_src0_data = '0;
    reg_src1_data = '0;
    imm_data = '0;
    imm_data_vld = '0;
    dst_reg = '0;
    dst_addr = '0;
    exec_ctrl = '0;
    d_mem_data_in = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", s_reset_, s_cycle_counter, s_print_en, s_latch_ret_addr, s_sp_msb_10_8, s_reg0, s_reg1, s_reg2, s_reg3, s_cr, s_next_addr, s_execute_en, s_reg_src0_data, s_reg_src1_data, s_imm_data, s_imm_data_vld, s_dst_reg, s_dst_addr, s_exec_ctrl, s_d_mem_data_in);
      if (scan != 20) break;
      reset_ = s_reset_[0];
      cycle_counter = s_cycle_counter;
      print_en = s_print_en;
      latch_ret_addr = s_latch_ret_addr;
      sp_msb_10_8 = s_sp_msb_10_8;
      reg0 = s_reg0;
      reg1 = s_reg1;
      reg2 = s_reg2;
      reg3 = s_reg3;
      cr = s_cr;
      next_addr = s_next_addr;
      execute_en = s_execute_en;
      reg_src0_data = s_reg_src0_data;
      reg_src1_data = s_reg_src1_data;
      imm_data = s_imm_data;
      imm_data_vld = s_imm_data_vld;
      dst_reg = s_dst_reg;
      dst_addr = s_dst_addr;
      exec_ctrl = s_exec_ctrl;
      d_mem_data_in = s_d_mem_data_in;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", e_cr_update, e_cr_update_en, e_reg_wr_data, e_reg_wr_sel, e_reg_wr_en, e_d_mem_addr, e_d_mem_data_out, e_d_mem_en, e_d_mem_rd, e_d_mem_wr, e_pc_branch, e_ret_addr, e_ret_addr_en, e_status_reg);
      if (scan != 14) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (((^cr_update !== 1'bx) && (cr_update !== e_cr_update)) ||
          ((^cr_update_en !== 1'bx) && (cr_update_en !== e_cr_update_en)) ||
          ((^reg_wr_data !== 1'bx) && (reg_wr_data !== e_reg_wr_data)) ||
          ((^reg_wr_sel !== 1'bx) && (reg_wr_sel !== e_reg_wr_sel)) ||
          ((^reg_wr_en !== 1'bx) && (reg_wr_en !== e_reg_wr_en)) ||
          ((^d_mem_addr !== 1'bx) && (d_mem_addr !== e_d_mem_addr)) ||
          ((^d_mem_data_out !== 1'bx) && (d_mem_data_out !== e_d_mem_data_out)) ||
          ((^d_mem_en !== 1'bx) && (d_mem_en !== e_d_mem_en)) ||
          ((^d_mem_rd !== 1'bx) && (d_mem_rd !== e_d_mem_rd)) ||
          ((^d_mem_wr !== 1'bx) && (d_mem_wr !== e_d_mem_wr)) ||
          ((^pc_branch !== 1'bx) && (pc_branch !== e_pc_branch)) ||
          ((^ret_addr !== 1'bx) && (ret_addr !== e_ret_addr)) ||
          ((^ret_addr_en !== 1'bx) && (ret_addr_en !== e_ret_addr_en)) ||
          ((^status_reg !== 1'bx) && (status_reg !== e_status_reg))) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(cr_update=%h cr_update_en=%h reg_wr_data=%h reg_wr_sel=%h reg_wr_en=%h d_mem_addr=%h d_mem_data_out=%h d_mem_en=%h d_mem_rd=%h d_mem_wr=%h pc_branch=%h ret_addr=%h ret_addr_en=%h status_reg=%h) sc(e_cr_update=%h e_cr_update_en=%h e_reg_wr_data=%h e_reg_wr_sel=%h e_reg_wr_en=%h e_d_mem_addr=%h e_d_mem_data_out=%h e_d_mem_en=%h e_d_mem_rd=%h e_d_mem_wr=%h e_pc_branch=%h e_ret_addr=%h e_ret_addr_en=%h e_status_reg=%h)", cycle, cr_update, cr_update_en, reg_wr_data, reg_wr_sel, reg_wr_en, d_mem_addr, d_mem_data_out, d_mem_en, d_mem_rd, d_mem_wr, pc_branch, ret_addr, ret_addr_en, status_reg, e_cr_update, e_cr_update_en, e_reg_wr_data, e_reg_wr_sel, e_reg_wr_en, e_d_mem_addr, e_d_mem_data_out, e_d_mem_en, e_d_mem_rd, e_d_mem_wr, e_pc_branch, e_ret_addr, e_ret_addr_en, e_status_reg);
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
      $display("[rtl] NOOBS_CPU_EXECUTE COSIM PASS");
    end else begin
      $display("[rtl] NOOBS_CPU_EXECUTE COSIM FAIL");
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
