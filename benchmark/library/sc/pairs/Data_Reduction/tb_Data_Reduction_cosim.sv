// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_Data_Reduction_cosim;
  localparam integer REDUCTION_OP = 3'b000;
  localparam integer DATA_WIDTH = 4;
  localparam integer DATA_COUNT = 4;
  localparam integer TOTAL_INPUT_WIDTH = DATA_WIDTH * DATA_COUNT;

  reg [TOTAL_INPUT_WIDTH-1:0] data_in;
  wire [DATA_WIDTH-1:0] reduced_data_out;

  Data_Reduction #(
    .REDUCTION_OP(REDUCTION_OP),
    .DATA_WIDTH(DATA_WIDTH),
    .DATA_COUNT(DATA_COUNT)
  ) dut (
    .data_in(data_in),
    .reduced_data_out(reduced_data_out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [TOTAL_INPUT_WIDTH-1:0] s_data_in;
  reg [DATA_WIDTH-1:0] e_reduced_data_out;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    data_in = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      scan = $fscanf(fd_stim, "%h\n", s_data_in);
      if (scan != 1) break;
      data_in = s_data_in;

      #1;

      scan = $fscanf(fd_exp, "%h\n", e_reduced_data_out);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (reduced_data_out !== e_reduced_data_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(reduced_data_out=%h) sc(e_reduced_data_out=%h)", cycle, reduced_data_out, e_reduced_data_out);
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
      $display("[rtl] DATA_REDUCTION COSIM PASS");
    end else begin
      $display("[rtl] DATA_REDUCTION COSIM FAIL");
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
