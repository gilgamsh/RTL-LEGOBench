module coeff_ram #(
  parameter NUM_COEFFS  = 32,
  parameter DATA_WIDTH  = 16
)
(
  input  logic                          clk,
  input  logic [(NUM_COEFFS<=1?1:$clog2(NUM_COEFFS))-1:0] addr,
  output logic [DATA_WIDTH-1:0]         data_out
);

  // Memory array for coefficients.
  logic [DATA_WIDTH-1:0] mem [0:NUM_COEFFS-1];
  integer i;

  // Deterministic phase-major default coefficients: 1, 2, ..., NUM_COEFFS.
  // Verification may still overwrite mem hierarchically before operation.
  initial begin
    for (i=0; i<NUM_COEFFS; i=i+1)
      mem[i] = DATA_WIDTH'(i + 1);
  end

  // Synchronous read.
  always_ff @(posedge clk) begin
    data_out <= mem[addr];
  end

endmodule
