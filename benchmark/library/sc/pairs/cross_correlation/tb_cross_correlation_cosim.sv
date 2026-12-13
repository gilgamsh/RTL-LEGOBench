// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_cross_correlation_cosim;
  localparam integer NS_DATA_IN = 5;
  localparam integer NBW_DATA_IN = 2;
  localparam integer NBI_DATA_IN = 1;
  localparam integer NBW_ENERGY = 5;
  localparam integer N_ADDER_LEVELS = $clog2(NS_DATA_IN);
  localparam integer NBW_ADDER_TREE_IN = NBW_DATA_IN+2;
  localparam integer NBW_ADDER_TREE_OUT = NBW_ADDER_TREE_IN+N_ADDER_LEVELS;

  reg clk;
  reg [1-1:0] i_enable;
  reg [NBW_DATA_IN*NS_DATA_IN-1:0] i_data_i;
  reg [NBW_DATA_IN*NS_DATA_IN-1:0] i_data_q;
  reg [NS_DATA_IN-1:0] i_conj_seq_i;
  reg [NS_DATA_IN-1:0] i_conj_seq_q;
  wire [NBW_ENERGY-1:0] o_energy;

  cross_correlation #(
    .NS_DATA_IN(NS_DATA_IN),
    .NBW_DATA_IN(NBW_DATA_IN),
    .NBI_DATA_IN(NBI_DATA_IN),
    .NBW_ENERGY(NBW_ENERGY)
  ) dut (
    .clk(clk),
    .i_enable(i_enable),
    .i_data_i(i_data_i),
    .i_data_q(i_data_q),
    .i_conj_seq_i(i_conj_seq_i),
    .i_conj_seq_q(i_conj_seq_q),
    .o_energy(o_energy)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_i_enable;
  reg [NBW_DATA_IN*NS_DATA_IN-1:0] s_i_data_i;
  reg [NBW_DATA_IN*NS_DATA_IN-1:0] s_i_data_q;
  reg [NS_DATA_IN-1:0] s_i_conj_seq_i;
  reg [NS_DATA_IN-1:0] s_i_conj_seq_q;
  reg [NBW_ENERGY-1:0] e_o_energy;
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
    i_enable = '0;
    i_data_i = '0;
    i_data_q = '0;
    i_conj_seq_i = '0;
    i_conj_seq_q = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h\n", s_i_enable, s_i_data_i, s_i_data_q, s_i_conj_seq_i, s_i_conj_seq_q);
      if (scan != 5) break;
      i_enable = s_i_enable;
      i_data_i = s_i_data_i;
      i_data_q = s_i_data_q;
      i_conj_seq_i = s_i_conj_seq_i;
      i_conj_seq_q = s_i_conj_seq_q;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", e_o_energy);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_energy !== e_o_energy) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_energy=%h) sc(e_o_energy=%h)", cycle, o_energy, e_o_energy);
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
      $display("[rtl] CROSS_CORRELATION COSIM PASS");
    end else begin
      $display("[rtl] CROSS_CORRELATION COSIM FAIL");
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
