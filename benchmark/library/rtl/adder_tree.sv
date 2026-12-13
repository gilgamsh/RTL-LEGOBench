module adder_tree #(
  parameter NUM_INPUTS = 8,
  parameter DATA_WIDTH = 32,
  localparam GROWTH = NUM_INPUTS <= 1 ? 0 : $clog2(NUM_INPUTS),
  localparam OUTPUT_WIDTH = DATA_WIDTH + GROWTH,
  localparam LATENCY = GROWTH + 1
) (
  input  logic clk,
  input  logic arst_n,
  input  logic valid_in,
  input  logic [DATA_WIDTH-1:0] data_in [0:NUM_INPUTS-1],
  output logic [OUTPUT_WIDTH-1:0] sum_out,
  output logic valid_out
);
  logic [OUTPUT_WIDTH-1:0] sum_comb;
  logic [OUTPUT_WIDTH-1:0] sum_pipeline [0:LATENCY-1];
  logic [LATENCY-1:0] valid_pipeline;
  integer sum_index;
  integer pipe_index;

  always_comb begin
    sum_comb = '0;
    for (sum_index=0; sum_index<NUM_INPUTS; sum_index=sum_index+1)
      sum_comb = sum_comb
          + {{GROWTH{data_in[sum_index][DATA_WIDTH-1]}},data_in[sum_index]};
  end

  always_ff @(posedge clk or negedge arst_n) begin
    if (!arst_n) begin
      for (pipe_index=0; pipe_index<LATENCY; pipe_index=pipe_index+1)
        sum_pipeline[pipe_index] <= '0;
      valid_pipeline <= '0;
    end else begin
      sum_pipeline[0] <= sum_comb;
      valid_pipeline[0] <= valid_in;
      for (pipe_index=1; pipe_index<LATENCY; pipe_index=pipe_index+1) begin
        sum_pipeline[pipe_index] <= sum_pipeline[pipe_index-1];
        valid_pipeline[pipe_index] <= valid_pipeline[pipe_index-1];
      end
    end
  end

  assign sum_out = sum_pipeline[LATENCY-1];
  assign valid_out = valid_pipeline[LATENCY-1];
endmodule
