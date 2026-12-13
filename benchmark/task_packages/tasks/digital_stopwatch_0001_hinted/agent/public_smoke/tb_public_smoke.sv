`timescale 1ns/1ps
module tb;
  logic clk=0, reset=0, start_stop=0;
  logic [5:0] seconds, minutes;
  logic hour, second_pulse, minute_pulse, hour_pulse, beep;
  
  dig_stopwatch_top #(.CLK_FREQ(2)) dut(.*);
always #5 clk = ~clk;
initial begin
  reset=1; #1; if (seconds !== 0 || minutes !== 0 || hour !== 0 || beep !== 0) $fatal(1, "reset");
  reset=0; start_stop=1; repeat (2) @(posedge clk); #1;
  if (seconds !== 1 || second_pulse !== 1'b1) $fatal(1, "second");
  $display("digital_stopwatch_0001 PASS"); $finish;
end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
