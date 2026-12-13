module edma_sec_checker_edma_0008 #(
  parameter AW = 32
) (
  input  logic         clk,
  input  logic         nreset,
  input  logic [AW-1:0] srcaddr,
  input  logic [AW-1:0] dstaddr,
  input  logic [AW-1:0] secure_base,
  input  logic [AW-1:0] secure_mask,
  output logic         violation
);
  always_ff @(posedge clk or negedge nreset) begin
    if (!nreset)
      violation <= 1'b0;
    else
      violation <= (|secure_mask) &&
        (((srcaddr & secure_mask) != (secure_base & secure_mask)) ||
         ((dstaddr & secure_mask) != (secure_base & secure_mask)));
  end
endmodule
