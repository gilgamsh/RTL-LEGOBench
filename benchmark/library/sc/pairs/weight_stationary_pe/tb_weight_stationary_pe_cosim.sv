// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_weight_stationary_pe_cosim;
  localparam integer DATA_WIDTH = 8;

  reg clk;
  reg reset;
  reg [1-1:0] load_weight;
  reg [1-1:0] valid;
  reg [DATA_WIDTH-1:0] input_in;
  reg [DATA_WIDTH-1:0] weight;
  reg [DATA_WIDTH-1:0] psum_in;
  wire [DATA_WIDTH-1:0] input_out;
  wire [DATA_WIDTH-1:0] psum_out;

  weight_stationary_pe #(
    .DATA_WIDTH(DATA_WIDTH)
  ) dut (
    .clk(clk),
    .reset(reset),
    .load_weight(load_weight),
    .valid(valid),
    .input_in(input_in),
    .weight(weight),
    .psum_in(psum_in),
    .input_out(input_out),
    .psum_out(psum_out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_reset;
  reg [1-1:0] s_load_weight;
  reg [1-1:0] s_valid;
  reg [DATA_WIDTH-1:0] s_input_in;
  reg [DATA_WIDTH-1:0] s_weight;
  reg [DATA_WIDTH-1:0] s_psum_in;
  reg [DATA_WIDTH-1:0] e_input_out;
  reg [DATA_WIDTH-1:0] e_psum_out;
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
    reset = 1'b0;
    load_weight = '0;
    valid = '0;
    input_in = '0;
    weight = '0;
    psum_in = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h\n", s_reset, s_load_weight, s_valid, s_input_in, s_weight, s_psum_in);
      if (scan != 6) break;
      reset = s_reset[0];
      load_weight = s_load_weight;
      valid = s_valid;
      input_in = s_input_in;
      weight = s_weight;
      psum_in = s_psum_in;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_input_out, e_psum_out);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (input_out !== e_input_out ||
          psum_out !== e_psum_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(input_out=%h psum_out=%h) sc(e_input_out=%h e_psum_out=%h)", cycle, input_out, psum_out, e_input_out, e_psum_out);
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
      $display("[rtl] WEIGHT_STATIONARY_PE COSIM PASS");
    end else begin
      $display("[rtl] WEIGHT_STATIONARY_PE COSIM FAIL");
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
