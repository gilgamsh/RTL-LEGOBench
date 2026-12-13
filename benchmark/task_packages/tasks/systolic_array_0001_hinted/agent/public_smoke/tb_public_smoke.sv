`timescale 1ns/1ps
module tb #(parameter integer DATA_WIDTH=8);
  
  logic clk=0, reset=0, load_weights=0, start=0;
  logic [DATA_WIDTH-1:0] w00,w01,w10,w11,x0,x1,y0,y1;
  logic done;

  systolic_array #(.DATA_WIDTH(DATA_WIDTH)) dut(
    .clk,.reset,.load_weights,.start,.w00,.w01,.w10,.w11,.x0,.x1,.y0,.y1,.done
  );
always #5 clk = ~clk;
  integer cycles;
  initial begin
    w00=0; w01=0; w10=0; w11=0; x0=0; x1=0;
    #1 reset=1; #1;
    if ({y0,y1,done} !== 0) $fatal(1,"reset");
    @(negedge clk); reset=0; w00=1; w01=2; w10=3; w11=4; load_weights=1;
    @(negedge clk); load_weights=0; x0=5; x1=6; start=1;
    cycles=0;
    while(done !== 1 && cycles<20) begin @(posedge clk); #1; cycles=cycles+1; end
    if (done !== 1 || y0 !== 23 || y1 !== 34) $fatal(1,"matrix-vector multiply");
    @(negedge clk); start=0;
    @(posedge clk); #1; if (done !== 0) $fatal(1,"completion handshake");
    $display("systolic_array_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
