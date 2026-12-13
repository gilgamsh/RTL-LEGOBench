`timescale 1ns/1ps
//-----------------------------------------------------------------------------
// modular_multiplier module: Computes (A * B) mod mod_val
// Implements sequential double-and-add with reduction at every step.
//-----------------------------------------------------------------------------
module modular_multiplier #(
    parameter WIDTH = 8
)(
    input                     clk,
    input                     rst,
    input                     start,
    input      [WIDTH-1:0]    A,
    input      [WIDTH-1:0]    B,
    input      [WIDTH-1:0]    mod_val,
    output reg [WIDTH-1:0]    result,
    output reg                done
);
    reg [WIDTH-1:0] a_reg;
    reg [WIDTH-1:0] b_reg;
    reg [WIDTH-1:0] prod;
    reg [($clog2(WIDTH+1))-1:0] count;  // Iteration counter for WIDTH bits
    reg busy;

    function automatic [WIDTH-1:0] add_mod(
        input [WIDTH-1:0] left,
        input [WIDTH-1:0] right,
        input [WIDTH-1:0] modulus
    );
        reg [WIDTH:0] sum;
        reg [WIDTH:0] wide_modulus;
        begin
            sum = {1'b0, left} + {1'b0, right};
            wide_modulus = {1'b0, modulus};
            if (sum >= wide_modulus)
                sum = sum - wide_modulus;
            add_mod = sum[WIDTH-1:0];
        end
    endfunction

    always @(posedge clk) begin
        if(rst) begin
            result  <= 0;
            prod    <= 0;
            a_reg   <= 0;
            b_reg   <= 0;
            count   <= 0;
            busy    <= 0;
            done    <= 0;
        end else begin
            if(start && !busy) begin
                if (mod_val == 0) begin
                    result <= 0;
                    busy <= 0;
                    done <= 1;
                end else begin
                    busy    <= 1;
                    a_reg   <= A % mod_val;
                    b_reg   <= B;
                    prod    <= 0;
                    count   <= WIDTH;
                    done    <= 0;
                end
            end else if(busy) begin
                if(count > 0) begin
                    // If the current LSB is 1, add the reduced multiplicand.
                    if(b_reg[0] == 1'b1)
                        prod <= add_mod(prod, a_reg, mod_val);
                    a_reg <= add_mod(a_reg, a_reg, mod_val);
                    b_reg <= b_reg >> 1;
                    count <= count - 1;
                end else begin
                    result <= prod;
                    done   <= 1;
                    busy   <= 0;
                end
            end else begin
                done <= 0;
            end
        end
    end
endmodule
