module dig_stopwatch (
  input logic clk,
  input logic reset,
  input logic tick_1hz,
  output logic [5:0] seconds,
  output logic [5:0] minutes,
  output logic hour,
  output logic second_pulse,
  output logic minute_pulse,
  output logic hour_pulse,
  output logic beep
);
  always_ff @(posedge clk or posedge reset) begin
    if (reset) begin
      seconds <= 6'd0;
      minutes <= 6'd0;
      hour <= 1'b0;
      second_pulse <= 1'b0;
      minute_pulse <= 1'b0;
      hour_pulse <= 1'b0;
      beep <= 1'b0;
    end else begin
      second_pulse <= 1'b0;
      minute_pulse <= 1'b0;
      hour_pulse <= 1'b0;

      if (tick_1hz) begin
        if (hour && (minutes == 0) && (seconds == 0)) begin
          // The first tick after the terminal rollover clears the held beep.
          beep <= 1'b0;
        end else begin
          if (beep)
            beep <= 1'b0;
          second_pulse <= 1'b1;
          if (seconds == 6'd59) begin
            seconds <= 6'd0;
            minute_pulse <= 1'b1;
            if (minutes == 6'd59) begin
              minutes <= 6'd0;
              hour <= 1'b1;
              hour_pulse <= 1'b1;
              beep <= 1'b1;
            end else begin
              minutes <= minutes + 1'b1;
            end
          end else begin
            seconds <= seconds + 1'b1;
          end
        end
      end
    end
  end
endmodule
