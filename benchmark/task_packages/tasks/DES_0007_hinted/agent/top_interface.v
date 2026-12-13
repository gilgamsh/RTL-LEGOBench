module des3_dec #(
  parameter NBW_DATA = 'd64,
  parameter NBW_KEY  = 'd192
) (
  input  logic              clk,
  input  logic              rst_async_n,
  input  logic              i_start,
  input  logic [1:NBW_DATA] i_data,
  input  logic [1:NBW_KEY]  i_key,
  output logic              o_done,
  output logic [1:NBW_DATA] o_data
);
endmodule
