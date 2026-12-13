module des3_enc #(
  parameter NBW_DATA = 64,
  parameter NBW_KEY  = 192
) (
  input  logic              clk,
  input  logic              rst_async_n,
  input  logic              i_valid,
  input  logic [1:NBW_DATA] i_data,
  input  logic [1:NBW_KEY]  i_key,
  output logic              o_valid,
  output logic [1:NBW_DATA] o_data
);
endmodule
