// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_Bit_Difference_Counter_cosim;
  localparam integer BIT_WIDTH = 3;
  localparam integer COUNT_WIDTH = $clog2(BIT_WIDTH + 1);

  reg [BIT_WIDTH-1:0] input_A;
  reg [BIT_WIDTH-1:0] input_B;
  wire [COUNT_WIDTH-1:0] bit_difference_count;

  Bit_Difference_Counter #(
    .BIT_WIDTH(BIT_WIDTH)
  ) dut (
    .input_A(input_A),
    .input_B(input_B),
    .bit_difference_count(bit_difference_count)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [BIT_WIDTH-1:0] s_input_A;
  reg [BIT_WIDTH-1:0] s_input_B;
  reg [COUNT_WIDTH-1:0] e_bit_difference_count;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    input_A = '0;
    input_B = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      scan = $fscanf(fd_stim, "%h %h\n", s_input_A, s_input_B);
      if (scan != 2) break;
      input_A = s_input_A;
      input_B = s_input_B;

      #1;

      scan = $fscanf(fd_exp, "%h\n", e_bit_difference_count);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (bit_difference_count !== e_bit_difference_count) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(bit_difference_count=%h) sc(e_bit_difference_count=%h)", cycle, bit_difference_count, e_bit_difference_count);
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
      $display("[rtl] BIT_DIFFERENCE_COUNTER COSIM PASS");
    end else begin
      $display("[rtl] BIT_DIFFERENCE_COUNTER COSIM FAIL");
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
