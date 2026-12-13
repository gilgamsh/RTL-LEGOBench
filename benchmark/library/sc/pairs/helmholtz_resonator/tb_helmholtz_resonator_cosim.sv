// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_helmholtz_resonator_cosim;
  localparam integer WIDTH = 16;
  localparam integer FRAC_BITS = 8;
  localparam integer CAL_TOLERANCE = 10;

  reg clk;
  reg [1-1:0] rst;
  reg [1-1:0] calibrate;
  reg [WIDTH-1:0] audio_in;
  reg [16-1:0] target_freq;
  reg [8-1:0] q_factor;
  wire [1-1:0] cal_done;
  wire [WIDTH-1:0] audio_out;

  helmholtz_resonator #(
    .WIDTH(WIDTH),
    .FRAC_BITS(FRAC_BITS),
    .CAL_TOLERANCE(CAL_TOLERANCE)
  ) dut (
    .clk(clk),
    .rst(rst),
    .calibrate(calibrate),
    .audio_in(audio_in),
    .target_freq(target_freq),
    .q_factor(q_factor),
    .cal_done(cal_done),
    .audio_out(audio_out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_rst;
  reg [1-1:0] s_calibrate;
  reg [WIDTH-1:0] s_audio_in;
  reg [16-1:0] s_target_freq;
  reg [8-1:0] s_q_factor;
  reg [1-1:0] e_cal_done;
  reg [WIDTH-1:0] e_audio_out;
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
    rst = '0;
    calibrate = '0;
    audio_in = '0;
    target_freq = '0;
    q_factor = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h\n", s_rst, s_calibrate, s_audio_in, s_target_freq, s_q_factor);
      if (scan != 5) break;
      rst = s_rst;
      calibrate = s_calibrate;
      audio_in = s_audio_in;
      target_freq = s_target_freq;
      q_factor = s_q_factor;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_cal_done, e_audio_out);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (cal_done !== e_cal_done ||
          audio_out !== e_audio_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(cal_done=%h audio_out=%h) sc(e_cal_done=%h e_audio_out=%h)", cycle, cal_done, audio_out, e_cal_done, e_audio_out);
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
      $display("[rtl] HELMHOLTZ_RESONATOR COSIM PASS");
    end else begin
      $display("[rtl] HELMHOLTZ_RESONATOR COSIM FAIL");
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
