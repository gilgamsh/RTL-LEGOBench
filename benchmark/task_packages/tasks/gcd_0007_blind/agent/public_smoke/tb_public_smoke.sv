`timescale 1ns/1ps
module tb #(parameter integer WIDTH=8);
  logic clk=0,rst=1,start_key_check=0,key_valid,done_key_check,done_encryption;
  logic [WIDTH-1:0] candidate_e,totient,plaintext,modulus,ciphertext;
  
  crypto_accelerator #(.WIDTH(WIDTH)) dut(.*);
always #5 clk = ~clk;
  initial begin
    candidate_e=0; totient=0; plaintext=0; modulus=0;
    repeat(2) @(posedge clk); #1;
    if (ciphertext !== 0 || key_valid !== 0 || done_key_check !== 0 || done_encryption !== 0) $fatal(1,"reset");
    // gcd(3,8)=1 and 2**3 mod 5=3.
    @(negedge clk); rst=0; candidate_e=3; totient=8; plaintext=2; modulus=5; start_key_check=1;
    @(negedge clk); start_key_check=0;
    wait (done_key_check === 1 && done_encryption === 1); #1;
    if (key_valid !== 1 || ciphertext !== 3) $fatal(1,"small modular exponentiation");
    $display("gcd_0007 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
