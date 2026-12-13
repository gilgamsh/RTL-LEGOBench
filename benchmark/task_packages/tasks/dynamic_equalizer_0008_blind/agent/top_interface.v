module equalizer_top #(
  parameter TAP_NUM=7, parameter DATA_WIDTH=16, parameter COEFF_WIDTH=16,
  parameter MU=15, parameter LUT_SIZE=16
) (
  input logic clk, input logic rst_n, input logic [3:0] noise_index,
  input logic signed [DATA_WIDTH-1:0] noise_scale,
  input logic signed [DATA_WIDTH-1:0] data_in_real,
  input logic signed [DATA_WIDTH-1:0] data_in_imag,
  output logic signed [DATA_WIDTH-1:0] data_out_real,
  output logic signed [DATA_WIDTH-1:0] data_out_imag
);
endmodule
