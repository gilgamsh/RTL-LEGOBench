// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_noobs_cpu_reg_file_cosim;
  localparam integer REG_WIDTH = 8;

  reg clk;
  reg reset_;
  reg [2-1:0] rd_sel_0;
  reg [1-1:0] rd_en_0;
  reg [2-1:0] rd_sel_1;
  reg [1-1:0] rd_en_1;
  reg [2-1:0] wr_sel;
  reg [1-1:0] wr_en;
  reg [REG_WIDTH-1:0] wr_data;
  wire [REG_WIDTH-1:0] reg0;
  wire [REG_WIDTH-1:0] reg1;
  wire [REG_WIDTH-1:0] reg2;
  wire [REG_WIDTH-1:0] reg3;
  wire [REG_WIDTH-1:0] rd_data_0;
  wire [REG_WIDTH-1:0] rd_data_1;

  reg_file #(

  ) dut (
    .clk(clk),
    .reset_(reset_),
    .rd_sel_0(rd_sel_0),
    .rd_en_0(rd_en_0),
    .rd_sel_1(rd_sel_1),
    .rd_en_1(rd_en_1),
    .wr_sel(wr_sel),
    .wr_en(wr_en),
    .wr_data(wr_data),
    .reg0(reg0),
    .reg1(reg1),
    .reg2(reg2),
    .reg3(reg3),
    .rd_data_0(rd_data_0),
    .rd_data_1(rd_data_1)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_reset_;
  reg [2-1:0] s_rd_sel_0;
  reg [1-1:0] s_rd_en_0;
  reg [2-1:0] s_rd_sel_1;
  reg [1-1:0] s_rd_en_1;
  reg [2-1:0] s_wr_sel;
  reg [1-1:0] s_wr_en;
  reg [REG_WIDTH-1:0] s_wr_data;
  reg [REG_WIDTH-1:0] e_reg0;
  reg [REG_WIDTH-1:0] e_reg1;
  reg [REG_WIDTH-1:0] e_reg2;
  reg [REG_WIDTH-1:0] e_reg3;
  reg [REG_WIDTH-1:0] e_rd_data_0;
  reg [REG_WIDTH-1:0] e_rd_data_1;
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
    rd_sel_0 = '0;
    rd_en_0 = '0;
    rd_sel_1 = '0;
    rd_en_1 = '0;
    wr_sel = '0;
    wr_en = '0;
    wr_data = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h\n", s_reset_, s_rd_sel_0, s_rd_en_0, s_rd_sel_1, s_rd_en_1, s_wr_sel, s_wr_en, s_wr_data);
      if (scan != 8) break;
      reset_ = s_reset_[0];
      rd_sel_0 = s_rd_sel_0;
      rd_en_0 = s_rd_en_0;
      rd_sel_1 = s_rd_sel_1;
      rd_en_1 = s_rd_en_1;
      wr_sel = s_wr_sel;
      wr_en = s_wr_en;
      wr_data = s_wr_data;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h\n", e_reg0, e_reg1, e_reg2, e_reg3, e_rd_data_0, e_rd_data_1);
      if (scan != 6) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (reg0 !== e_reg0 ||
          reg1 !== e_reg1 ||
          reg2 !== e_reg2 ||
          reg3 !== e_reg3 ||
          rd_data_0 !== e_rd_data_0 ||
          rd_data_1 !== e_rd_data_1) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(reg0=%h reg1=%h reg2=%h reg3=%h rd_data_0=%h rd_data_1=%h) sc(e_reg0=%h e_reg1=%h e_reg2=%h e_reg3=%h e_rd_data_0=%h e_rd_data_1=%h)", cycle, reg0, reg1, reg2, reg3, rd_data_0, rd_data_1, e_reg0, e_reg1, e_reg2, e_reg3, e_rd_data_0, e_rd_data_1);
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
      $display("[rtl] NOOBS_CPU_REG_FILE COSIM PASS");
    end else begin
      $display("[rtl] NOOBS_CPU_REG_FILE COSIM FAIL");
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
