// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_dig_stopwatch_cosim;
  reg       clk;
  reg       reset;
  reg       tick_1hz;
  wire [5:0] seconds;
  wire [5:0] minutes;
  wire       hour;
  wire       second_pulse;
  wire       minute_pulse;
  wire       hour_pulse;
  wire       beep;

  dig_stopwatch dut (
    .clk(clk),
    .reset(reset),
    .tick_1hz(tick_1hz),
    .seconds(seconds),
    .minutes(minutes),
    .hour(hour),
    .second_pulse(second_pulse),
    .minute_pulse(minute_pulse),
    .hour_pulse(hour_pulse),
    .beep(beep)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_tick;
  reg [63:0]   exp_seconds;
  reg [63:0]   exp_minutes;
  reg [63:0]   exp_hour;
  reg [63:0]   exp_sp;
  reg [63:0]   exp_mp;
  reg [63:0]   exp_hp;
  reg [63:0]   exp_beep;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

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
    tick_1hz = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d\n", stim_reset, stim_tick);
      if (scan != 2) begin
        break;
      end
      reset = stim_reset[0];
      tick_1hz = stim_tick[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %d %d %d %d %d\n", exp_seconds, exp_minutes,
                     exp_hour, exp_sp, exp_mp, exp_hp, exp_beep);
      if (scan != 7) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (seconds !== exp_seconds[5:0] || minutes !== exp_minutes[5:0] ||
          hour !== exp_hour[0] || second_pulse !== exp_sp[0] ||
          minute_pulse !== exp_mp[0] || hour_pulse !== exp_hp[0] ||
          beep !== exp_beep[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(%0d:%0d:%0d sp=%b mp=%b hp=%b beep=%b) sc(%0d:%0d:%0d sp=%b mp=%b hp=%b beep=%b)",
                 cycle, hour, minutes, seconds, second_pulse, minute_pulse,
                 hour_pulse, beep, exp_hour[0], exp_minutes[5:0],
                 exp_seconds[5:0], exp_sp[0], exp_mp[0], exp_hp[0], exp_beep[0]);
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
      $display("[rtl] DIG_STOPWATCH COSIM PASS");
    end else begin
      $display("[rtl] DIG_STOPWATCH COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #50000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
