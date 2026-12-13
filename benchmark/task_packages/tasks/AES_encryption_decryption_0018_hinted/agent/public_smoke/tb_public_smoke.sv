module tb;
  logic clk=0,rst_async_n=1,i_encrypt=0,i_update_padding_mode=0,i_reset_counter=0,i_update_iv=0,i_update_mode=0,i_update_key=0,i_start=0;
  logic [1:0] i_padding_mode=0; logic [3:0] i_padding_bytes=0; logic [127:0] i_iv=0,i_data=0,o_data; logic [2:0] i_mode=0; logic [255:0] i_key=0; logic o_done;
  padding_top dut(.*); always #5 clk=~clk;
  initial begin rst_async_n=0; #1; if(o_done!==0 && o_done!==1) $fatal; rst_async_n=1; repeat(3) @(posedge clk); i_start=1; @(posedge clk); i_start=0; repeat(8) @(posedge clk); $display("AES_encryption_decryption_0018 public smoke PASS"); $finish; end
endmodule
