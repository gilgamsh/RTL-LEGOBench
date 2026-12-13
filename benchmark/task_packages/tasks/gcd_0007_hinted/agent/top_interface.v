module crypto_accelerator #(parameter integer WIDTH=8)(
 input logic clk,input logic rst,input logic [WIDTH-1:0] candidate_e,
 input logic [WIDTH-1:0] totient,input logic start_key_check,
 output logic key_valid,output logic done_key_check,
 input logic [WIDTH-1:0] plaintext,input logic [WIDTH-1:0] modulus,
 output logic [WIDTH-1:0] ciphertext,output logic done_encryption
);
endmodule
