// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_adder_tree_cosim;
  localparam integer NUM_INPUTS = 8;
  localparam integer DATA_WIDTH = 32;
  localparam integer GROWTH = $clog2(NUM_INPUTS);
  localparam integer OUTPUT_WIDTH = DATA_WIDTH + GROWTH;
  localparam integer LATENCY = GROWTH + 1;

  reg clk;
  reg arst_n;
  reg [1-1:0] valid_in;
  reg [DATA_WIDTH-1:0] data_in_0;
  reg [DATA_WIDTH-1:0] data_in_1;
  reg [DATA_WIDTH-1:0] data_in_2;
  reg [DATA_WIDTH-1:0] data_in_3;
  reg [DATA_WIDTH-1:0] data_in_4;
  reg [DATA_WIDTH-1:0] data_in_5;
  reg [DATA_WIDTH-1:0] data_in_6;
  reg [DATA_WIDTH-1:0] data_in_7;
  wire [OUTPUT_WIDTH-1:0] sum_out;
  wire [1-1:0] valid_out;
  reg [DATA_WIDTH-1:0] data_in [0:NUM_INPUTS-1];

  adder_tree #(
    .NUM_INPUTS(NUM_INPUTS),
    .DATA_WIDTH(DATA_WIDTH)
  ) dut (
    .clk(clk),
    .arst_n(arst_n),
    .valid_in(valid_in),
    .sum_out(sum_out),
    .valid_out(valid_out),
    .data_in(data_in)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_arst_n;
  reg [1-1:0] s_valid_in;
  reg [DATA_WIDTH-1:0] s_data_in_0;
  reg [DATA_WIDTH-1:0] s_data_in_1;
  reg [DATA_WIDTH-1:0] s_data_in_2;
  reg [DATA_WIDTH-1:0] s_data_in_3;
  reg [DATA_WIDTH-1:0] s_data_in_4;
  reg [DATA_WIDTH-1:0] s_data_in_5;
  reg [DATA_WIDTH-1:0] s_data_in_6;
  reg [DATA_WIDTH-1:0] s_data_in_7;
  reg [OUTPUT_WIDTH-1:0] e_sum_out;
  reg [1-1:0] e_valid_out;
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
    arst_n = 1'b0;
    valid_in = '0;
    data_in_0 = '0;
    data_in_1 = '0;
    data_in_2 = '0;
    data_in_3 = '0;
    data_in_4 = '0;
    data_in_5 = '0;
    data_in_6 = '0;
    data_in_7 = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h\n", s_arst_n, s_valid_in, s_data_in_0, s_data_in_1, s_data_in_2, s_data_in_3, s_data_in_4, s_data_in_5, s_data_in_6, s_data_in_7);
      if (scan != 10) break;
      arst_n = s_arst_n[0];
      valid_in = s_valid_in;
      data_in[0] = s_data_in_0;
      data_in[1] = s_data_in_1;
      data_in[2] = s_data_in_2;
      data_in[3] = s_data_in_3;
      data_in[4] = s_data_in_4;
      data_in[5] = s_data_in_5;
      data_in[6] = s_data_in_6;
      data_in[7] = s_data_in_7;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_sum_out, e_valid_out);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (sum_out !== e_sum_out ||
          valid_out !== e_valid_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(sum_out=%h valid_out=%h) sc(e_sum_out=%h e_valid_out=%h)", cycle, sum_out, valid_out, e_sum_out, e_valid_out);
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
      $display("[rtl] ADDER_TREE COSIM PASS");
    end else begin
      $display("[rtl] ADDER_TREE COSIM FAIL");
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
