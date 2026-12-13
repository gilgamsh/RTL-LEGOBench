// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_adder_2d_layers_cosim;
  localparam integer NBW_IN = 8;
  localparam integer NS_IN = 8;
  localparam integer N_LEVELS = 3;
  localparam integer REGS = 8'b00000000;
  localparam integer NBW_ADDER_TREE_OUT = NBW_IN+N_LEVELS;
  localparam integer NBW_ENERGY = 5;

  reg clk;
  reg [1-1:0] i_enable;
  reg [NBW_IN*NS_IN-1:0] i_data_i;
  reg [NBW_IN*NS_IN-1:0] i_data_q;
  wire [(NBW_IN+N_LEVELS)-1:0] o_data_i;
  wire [(NBW_IN+N_LEVELS)-1:0] o_data_q;
  wire [NBW_ENERGY-1:0] o_energy;

  adder_2d_layers #(
    .NBW_IN(NBW_IN),
    .NS_IN(NS_IN),
    .N_LEVELS(N_LEVELS),
    .REGS(REGS),
    .NBW_ADDER_TREE_OUT(NBW_ADDER_TREE_OUT),
    .NBW_ENERGY(NBW_ENERGY)
  ) dut (
    .clk(clk),
    .i_enable(i_enable),
    .i_data_i(i_data_i),
    .i_data_q(i_data_q),
    .o_data_i(o_data_i),
    .o_data_q(o_data_q),
    .o_energy(o_energy)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_i_enable;
  reg [NBW_IN*NS_IN-1:0] s_i_data_i;
  reg [NBW_IN*NS_IN-1:0] s_i_data_q;
  reg [(NBW_IN+N_LEVELS)-1:0] e_o_data_i;
  reg [(NBW_IN+N_LEVELS)-1:0] e_o_data_q;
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
      scan = $fscanf(fd_stim, "%h %h %h\n", s_i_enable, s_i_data_i, s_i_data_q);
      if (scan != 3) break;
      i_enable = s_i_enable;
      i_data_i = s_i_data_i;
      i_data_q = s_i_data_q;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h\n", e_o_data_i, e_o_data_q, e_o_energy);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data_i !== e_o_data_i ||
          o_data_q !== e_o_data_q ||
          o_energy !== e_o_energy) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_data_i=%h o_data_q=%h o_energy=%h) sc(e_o_data_i=%h e_o_data_q=%h e_o_energy=%h)", cycle, o_data_i, o_data_q, o_energy, e_o_data_i, e_o_data_q, e_o_energy);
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
      $display("[rtl] ADDER_2D_LAYERS COSIM PASS");
    end else begin
      $display("[rtl] ADDER_2D_LAYERS COSIM FAIL");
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
