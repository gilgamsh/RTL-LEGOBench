`timescale 1ns/1ps
module tb;
 parameter DEPTH=8,DATA_W=8;
 logic clk=0,reset=0,if_wakeup_i=0,wr_valid_i=0,wr_done_i=0,rd_valid_i=0,qreqn_i=1;
 logic[DATA_W-1:0]wr_payload_i=0,rd_payload_o,held;logic wr_flush_o,qacceptn_o,qactive_o;integer i,failures=0;
 low_power_channel #(.DEPTH(DEPTH),.DATA_W(DATA_W))dut(.*);always #5 clk=~clk;
 task automatic push(input[DATA_W-1:0]x);begin @(negedge clk);wr_payload_i=x;wr_valid_i=1;@(negedge clk);wr_valid_i=0;end endtask
 task automatic pop(input[DATA_W-1:0]x);begin @(negedge clk);rd_valid_i=1;#1;if(rd_payload_o!==x)begin $display("FIFO mismatch");failures++;end @(negedge clk);rd_valid_i=0;end endtask
 initial begin
  #1 reset=1;#1;if(qacceptn_o!==1||qactive_o!==0||wr_flush_o!==0||rd_payload_o!=='0)failures++;reset=0;
  for(i=0;i<DEPTH;i++)push(i+8'h20);push(8'hee);
  for(i=0;i<DEPTH;i++)pop(i+8'h20);held=rd_payload_o;
  @(negedge clk);rd_valid_i=1;@(negedge clk);rd_valid_i=0;if(rd_payload_o!==held)begin $display("underflow changed output");failures++;end
  push(8'ha0);qreqn_i=0;repeat(2)@(negedge clk);if(!wr_flush_o)failures++;
  wr_done_i=1;repeat(2)@(negedge clk);if(qacceptn_o===0)begin $display("accepted nonempty FIFO");failures++;end
  pop(8'ha0);repeat(2)@(negedge clk);if(qacceptn_o!==0)begin $display("did not accept empty completed request");failures++;end
  qreqn_i=1;repeat(3)@(negedge clk);if(qacceptn_o!==1)failures++;
  if_wakeup_i=1;#1;if(qactive_o!==1)begin $display("wakeup failed");failures++;end
  if_wakeup_i=0;repeat(2)@(negedge clk);if(qactive_o!==0)failures++;
  #2 reset=1;#1;if(qacceptn_o!==1||qactive_o!==0||wr_flush_o!==0||rd_payload_o!=='0)begin $display("async reset failed");failures++;end
  if(failures)$fatal(1,"%0d failures",failures);$display("low_power functional PASS DEPTH=%0d",DEPTH);$finish;
 end
endmodule
