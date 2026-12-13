module helmholtz_top_module (
  input logic clk, input logic rst, input logic calibrate,
  input logic signed [15:0] audio_in, input logic [15:0] base_freq,
  input logic [7:0] q_factor, input logic mod_enable,
  output logic [2:0] cal_done_flags, output logic signed [15:0] audio_out
);
endmodule
