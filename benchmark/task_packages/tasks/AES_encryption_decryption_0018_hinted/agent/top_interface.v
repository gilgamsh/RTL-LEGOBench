module padding_top #(
  parameter NBW_KEY = 256, parameter NBW_DATA = 128,
  parameter NBW_MODE = 3, parameter NBW_CNTR = 32,
  parameter NBW_PADD = 4, parameter NBW_PMOD = 2,
  parameter W3C_BYTE = 8'hAF
) (
  input logic clk, input logic rst_async_n, input logic i_encrypt,
  input logic i_update_padding_mode,
  input logic [NBW_PMOD-1:0] i_padding_mode,
  input logic [NBW_PADD-1:0] i_padding_bytes,
  input logic i_reset_counter, input logic i_update_iv,
  input logic [NBW_DATA-1:0] i_iv, input logic i_update_mode,
  input logic [NBW_MODE-1:0] i_mode, input logic i_update_key,
  input logic [NBW_KEY-1:0] i_key, input logic i_start,
  input logic [NBW_DATA-1:0] i_data, output logic o_done,
  output logic [NBW_DATA-1:0] o_data
);
endmodule
