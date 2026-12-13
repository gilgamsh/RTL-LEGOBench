// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_adder_tree_2d_cosim;
  localparam integer NBW_IN = 8;
  localparam integer NS_IN = 8;
  localparam integer N_LEVELS = 3;
  localparam integer REGS = 8'b00000101;

  reg clk;
  reg [NBW_IN*NS_IN-1:0] i_data;
  wire [(NBW_IN+N_LEVELS)-1:0] o_data;

  adder_tree_2d #(
    .NBW_IN(NBW_IN),
    .NS_IN(NS_IN),
    .N_LEVELS(N_LEVELS),
    .REGS(REGS)
  ) dut (
    .clk(clk),
    .i_data(i_data),
    .o_data(o_data)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [NBW_IN*NS_IN-1:0] s_i_data;
  reg [(NBW_IN+N_LEVELS)-1:0] e_o_data;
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
    i_data = '0;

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
      scan = $fscanf(fd_stim, "%h\n", s_i_data);
      if (scan != 1) break;
      i_data = s_i_data;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", e_o_data);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data !== e_o_data) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_data=%h) sc(e_o_data=%h)", cycle, o_data, e_o_data);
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
      $display("[rtl] ADDER_TREE_2D COSIM PASS");
    end else begin
      $display("[rtl] ADDER_TREE_2D COSIM FAIL");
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
