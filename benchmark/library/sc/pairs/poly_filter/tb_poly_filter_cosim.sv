// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_poly_filter_cosim;
  localparam integer M = 4;
  localparam integer TAPS = 8;
  localparam integer COEFF_WIDTH = 16;
  localparam integer DATA_WIDTH = 16;
  localparam integer ACC_WIDTH = DATA_WIDTH+COEFF_WIDTH+$clog2(TAPS);
  localparam integer GROWTH = $clog2(TAPS);
  localparam integer PHASE_WIDTH = (M<=1?1:$clog2(M));
  localparam integer ADDR_WIDTH = (M*TAPS<=1?1:$clog2(M*TAPS));

  reg clk;
  reg arst_n;
  reg [1-1:0] valid_in;
  reg [(M<=1?1:$clog2(M))-1:0] phase;
  reg [DATA_WIDTH-1:0] sample_buffer_0;
  reg [DATA_WIDTH-1:0] sample_buffer_1;
  reg [DATA_WIDTH-1:0] sample_buffer_2;
  reg [DATA_WIDTH-1:0] sample_buffer_3;
  reg [DATA_WIDTH-1:0] sample_buffer_4;
  reg [DATA_WIDTH-1:0] sample_buffer_5;
  reg [DATA_WIDTH-1:0] sample_buffer_6;
  reg [DATA_WIDTH-1:0] sample_buffer_7;
  wire [ACC_WIDTH-1:0] filter_out;
  wire [1-1:0] valid;
  reg [DATA_WIDTH-1:0] sample_buffer [0:TAPS-1];

  poly_filter #(
    .M(M),
    .TAPS(TAPS),
    .COEFF_WIDTH(COEFF_WIDTH),
    .DATA_WIDTH(DATA_WIDTH)
  ) dut (
    .clk(clk),
    .arst_n(arst_n),
    .valid_in(valid_in),
    .phase(phase),
    .filter_out(filter_out),
    .valid(valid),
    .sample_buffer(sample_buffer)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_arst_n;
  reg [1-1:0] s_valid_in;
  reg [(M<=1?1:$clog2(M))-1:0] s_phase;
  reg [DATA_WIDTH-1:0] s_sample_buffer_0;
  reg [DATA_WIDTH-1:0] s_sample_buffer_1;
  reg [DATA_WIDTH-1:0] s_sample_buffer_2;
  reg [DATA_WIDTH-1:0] s_sample_buffer_3;
  reg [DATA_WIDTH-1:0] s_sample_buffer_4;
  reg [DATA_WIDTH-1:0] s_sample_buffer_5;
  reg [DATA_WIDTH-1:0] s_sample_buffer_6;
  reg [DATA_WIDTH-1:0] s_sample_buffer_7;
  reg [ACC_WIDTH-1:0] e_filter_out;
  reg [1-1:0] e_valid;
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
    phase = '0;
    sample_buffer_0 = '0;
    sample_buffer_1 = '0;
    sample_buffer_2 = '0;
    sample_buffer_3 = '0;
    sample_buffer_4 = '0;
    sample_buffer_5 = '0;
    sample_buffer_6 = '0;
    sample_buffer_7 = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h\n", s_arst_n, s_valid_in, s_phase, s_sample_buffer_0, s_sample_buffer_1, s_sample_buffer_2, s_sample_buffer_3, s_sample_buffer_4, s_sample_buffer_5, s_sample_buffer_6, s_sample_buffer_7);
      if (scan != 11) break;
      arst_n = s_arst_n[0];
      valid_in = s_valid_in;
      phase = s_phase;
      sample_buffer[0] = s_sample_buffer_0;
      sample_buffer[1] = s_sample_buffer_1;
      sample_buffer[2] = s_sample_buffer_2;
      sample_buffer[3] = s_sample_buffer_3;
      sample_buffer[4] = s_sample_buffer_4;
      sample_buffer[5] = s_sample_buffer_5;
      sample_buffer[6] = s_sample_buffer_6;
      sample_buffer[7] = s_sample_buffer_7;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_filter_out, e_valid);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (filter_out !== e_filter_out ||
          valid !== e_valid) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(filter_out=%h valid=%h) sc(e_filter_out=%h e_valid=%h)", cycle, filter_out, valid, e_filter_out, e_valid);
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
      $display("[rtl] POLY_FILTER COSIM PASS");
    end else begin
      $display("[rtl] POLY_FILTER COSIM FAIL");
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
