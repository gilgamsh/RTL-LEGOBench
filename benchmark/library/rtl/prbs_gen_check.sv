/**************************************************************************
FILENAME:    prbs_gen_check.sv
DESCRIPTION: Generates a PRBS word or checks an incoming PRBS word.
**************************************************************************/

module prbs_gen_check #(
   parameter CHECK_MODE  = 0,
   parameter POLY_LENGTH = 31,
   parameter POLY_TAP    = 3,
   parameter WIDTH       = 16
) (
   input                    clk,
   input                    rst,
   input      [WIDTH-1:0]   data_in,
   output logic [WIDTH-1:0] data_out
);
   logic [POLY_LENGTH-1:0] prbs_reg;
   logic [POLY_LENGTH-1:0] prbs_next;
   logic [WIDTH-1:0] mismatch_next;
   logic [POLY_LENGTH-1:0] work_state;
   logic feedback;
   integer bit_index;

   // The original ascending declaration [1:POLY_LENGTH] maps tap N to
   // descending bit POLY_LENGTH-N. Preserve that mapping explicitly.
   always_comb begin
      work_state = prbs_reg;
      mismatch_next = '0;
      feedback = 1'b0;
      for (bit_index = 0; bit_index < WIDTH; bit_index++) begin
         feedback = work_state[POLY_LENGTH-POLY_TAP] ^ work_state[0];
         mismatch_next[bit_index] = feedback ^ data_in[bit_index];
         if (CHECK_MODE == 0)
            work_state = {feedback, work_state[POLY_LENGTH-1:1]};
         else
            work_state = {data_in[bit_index], work_state[POLY_LENGTH-1:1]};
      end
      prbs_next = work_state;
   end

   always_ff @(posedge clk) begin
      if (rst) begin
         prbs_reg <= {POLY_LENGTH{1'b1}};
         data_out <= {WIDTH{1'b1}};
      end else begin
         prbs_reg <= prbs_next;
         data_out <= mismatch_next;
      end
   end
endmodule
