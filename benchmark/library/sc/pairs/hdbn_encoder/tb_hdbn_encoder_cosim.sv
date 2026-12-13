// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_hdbn_encoder_cosim;
  localparam integer encoder_type = 3;
  localparam integer pulse_active_state = 1;
  localparam integer PIPE_DEPTH = 6;
  localparam integer ZERO_COUNT_WIDTH = $clog2(encoder_type+2);

  reg clk;
  reg reset_in;
  reg [1-1:0] clk_enable_in;
  reg [1-1:0] data_in;
  reg [1-1:0] output_gate_in;
  wire [1-1:0] p_out;
  wire [1-1:0] n_out;

  hdbn_encoder #(
    .encoder_type(encoder_type),
    .pulse_active_state(pulse_active_state)
  ) dut (
    .reset_in(reset_in),
    .clk_enable_in(clk_enable_in),
    .data_in(data_in),
    .output_gate_in(output_gate_in),
    .p_out(p_out),
    .n_out(n_out),
    .clk_in(clk)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_reset_in;
  reg [1-1:0] s_clk_enable_in;
  reg [1-1:0] s_data_in;
  reg [1-1:0] s_output_gate_in;
  reg [1-1:0] e_p_out;
  reg [1-1:0] e_n_out;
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
    reset_in = 1'b0;
    clk_enable_in = '0;
    data_in = '0;
    output_gate_in = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h\n", s_reset_in, s_clk_enable_in, s_data_in, s_output_gate_in);
      if (scan != 4) break;
      reset_in = s_reset_in[0];
      clk_enable_in = s_clk_enable_in;
      data_in = s_data_in;
      output_gate_in = s_output_gate_in;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_p_out, e_n_out);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (p_out !== e_p_out ||
          n_out !== e_n_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(p_out=%h n_out=%h) sc(e_p_out=%h e_n_out=%h)", cycle, p_out, n_out, e_p_out, e_n_out);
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
      $display("[rtl] HDBN_ENCODER COSIM PASS");
    end else begin
      $display("[rtl] HDBN_ENCODER COSIM FAIL");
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
