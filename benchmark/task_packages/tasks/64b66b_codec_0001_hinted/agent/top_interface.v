module top_64b66b_codec (
  input logic clk_in, input logic rst_in,
  input logic [63:0] enc_data_in, input logic [7:0] enc_control_in,
  output logic [65:0] enc_data_out,
  input logic dec_data_valid_in, input logic [65:0] dec_data_in,
  output logic [63:0] dec_data_out, output logic [7:0] dec_control_out,
  output logic dec_sync_error, output logic dec_error_out
);
endmodule
