module tb;
  localparam ECB=0,CBC=1,PCBC=2,CFB=3,OFB=4,CTR=5;
  logic clk=0,rst_async_n=1,i_encrypt,i_update_padding_mode,i_reset_counter;
  logic i_update_iv,i_update_mode,i_update_key,i_start,o_done,ref_done;
  logic [1:0] i_padding_mode; logic [3:0] i_padding_bytes;
  logic [2:0] i_mode; logic [127:0] i_iv,i_data,o_data,ref_data; logic [255:0] i_key;
  integer failures=0;
  integer enc_index,padding_index,count_index,sequence_index;
  padding_top dut(.*); always #5 clk=~clk;
  padding_top_oracle oracle(
    .clk(clk),.rst_async_n(rst_async_n),.i_encrypt(i_encrypt),
    .i_update_padding_mode(i_update_padding_mode),.i_padding_mode(i_padding_mode),
    .i_padding_bytes(i_padding_bytes),.i_reset_counter(i_reset_counter),
    .i_update_iv(i_update_iv),.i_iv(i_iv),.i_update_mode(i_update_mode),
    .i_mode(i_mode),.i_update_key(i_update_key),.i_key(i_key),
    .i_start(i_start),.i_data(i_data),.o_done(ref_done),.o_data(ref_data));

  task automatic configure(input logic enc,input logic[2:0] mode,input logic[1:0] pmode);
    begin @(negedge clk); i_encrypt=enc; i_update_mode=1; i_mode=mode;
      i_update_iv=1; i_iv=128'hffeeddccbbaa99887766554433221100;
      i_reset_counter=1; i_update_padding_mode=1; i_padding_mode=pmode;
      @(negedge clk); i_update_mode=0;i_update_iv=0;i_reset_counter=0;i_update_padding_mode=0; end
  endtask
  task automatic operate(input logic update_key,input logic[3:0] pads,input logic[127:0] expected);
    integer timeout;
    begin @(negedge clk); i_update_key=update_key;
      i_key=256'h000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f;
      i_data=128'h00112233445566778899aabbccddeeff;i_padding_bytes=pads;i_start=1;
      @(negedge clk);i_start=0;i_update_key=0;i_data=0;i_padding_bytes=0;
      timeout=0; while(!(o_done && ref_done) && timeout<100) begin @(negedge clk);timeout=timeout+1;end
      if(timeout==100) begin $display("timeout waiting for o_done");failures=failures+1;end
      else begin
        if(ref_data!==expected) begin $display("private oracle mismatch got=%h expected=%h",ref_data,expected);failures=failures+1;end
        if(o_data!==expected) begin $display("AES mismatch got=%h expected=%h",o_data,expected);failures=failures+1;end
      end
    end
  endtask
  task automatic operate_against_oracle(
    input logic update_key,input logic[3:0] pads,
    input logic[127:0] data_value,input logic[255:0] key_value);
    integer timeout;
    begin @(negedge clk); i_update_key=update_key;i_key=key_value;
      i_data=data_value;i_padding_bytes=pads;i_start=1;
      @(negedge clk);i_start=0;i_update_key=0;i_data=0;i_padding_bytes=0;
      timeout=0; while(!(o_done && ref_done) && timeout<100) begin @(negedge clk);timeout=timeout+1;end
      if(timeout==100) begin $display("oracle comparison timeout");failures=failures+1;end
      else if(o_data!==ref_data) begin
        $display("oracle mismatch enc=%0d mode=%0d padding_mode=%0d pads=%0d got=%h expected=%h",
                 i_encrypt,i_mode,i_padding_mode,pads,o_data,ref_data);
        failures=failures+1;
      end
    end
  endtask
  initial begin
    i_encrypt=1;i_update_padding_mode=0;i_padding_mode=0;i_padding_bytes=0;
    i_reset_counter=0;i_update_iv=0;i_iv=0;i_update_mode=0;i_mode=0;
    i_update_key=0;i_key=0;i_start=0;i_data=0;
    #1 rst_async_n=0; #2;
    if(o_done!==1 || o_data!==0 || ref_done!==1 || ref_data!==0) begin $display("reset outputs wrong");failures=failures+1;end
    rst_async_n=1; @(negedge clk);

    configure(1,ECB,0); operate(1,0,128'h8ea2b7ca516745bfeafc49904b496089);
    configure(1,CBC,0); operate(1,0,128'he999e41d4ca770da5387117b5d8f57ee);
    configure(1,PCBC,0);operate(1,0,128'he999e41d4ca770da5387117b5d8f57ee);
    configure(1,CFB,0); operate(1,0,128'h4c4f1e23993f4956bcf269a795d28106);
    configure(1,OFB,0); operate(1,0,128'h4c4f1e23993f4956bcf269a795d28106);
    configure(1,CTR,0); operate(1,0,128'h4bbbc01006e503a53feeb040843c25c4);

    configure(0,ECB,0); operate(1,0,128'heab487e68ec92db4ac288a24757b0262);
    configure(0,CBC,0); operate(1,0,128'h155a5a2a3563b43cdb4edf6046591362);
    configure(0,PCBC,0);operate(1,0,128'h155a5a2a3563b43cdb4edf6046591362);
    configure(0,CFB,0); operate(1,0,128'h4c4f1e23993f4956bcf269a795d28106);
    configure(0,OFB,0); operate(1,0,128'h4c4f1e23993f4956bcf269a795d28106);
    configure(0,CTR,0); operate(1,0,128'h4bbbc01006e503a53feeb040843c25c4);

    configure(1,ECB,0); operate(1,2,128'h5b590fb411c40885a7104dc2112a4f5a);
    configure(1,ECB,1); operate(1,2,128'h58722cc35456cfc89f34244780c44b1f);
    configure(1,ECB,2); operate(1,2,128'h7afe68524d1bddb3c83f3ef721567f26);
    configure(1,ECB,3); operate(1,2,128'h7155ad34e3f31e9ec3d4dc4625f36c55);

    // Updating decrypt-side configuration must not alter encrypt-side state.
    configure(1,CTR,0); operate(1,0,128'h4bbbc01006e503a53feeb040843c25c4);
    configure(0,ECB,0); operate(1,0,128'heab487e68ec92db4ac288a24757b0262);
    i_encrypt=1; operate(0,0,128'h764fe56a5a1002689755bc7dc2075ada);

    // Cover every legal padding count and mode in both directions with varied
    // inputs. The private oracle preserves CVDP's broad randomized semantics
    // while keeping the published testbench compact and deterministic.
    for(enc_index=0;enc_index<2;enc_index=enc_index+1) begin
      for(padding_index=0;padding_index<4;padding_index=padding_index+1) begin
        configure(enc_index[0],ECB,padding_index[1:0]);
        for(count_index=0;count_index<16;count_index=count_index+1) begin
          operate_against_oracle(count_index==0,count_index[3:0],
            128'h6bc1bee22e409f96e93d7e117393172a ^ count_index ^ (padding_index<<8) ^ (enc_index<<16),
            256'h603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4 ^ padding_index ^ enc_index);
        end
      end
    end

    // Consecutive CTR operations verify counter advancement and the corrected
    // {counter[31:16], IV[111:16], counter[15:0]} construction.
    for(enc_index=0;enc_index<2;enc_index=enc_index+1) begin
      configure(enc_index[0],CTR,0);
      for(sequence_index=0;sequence_index<4;sequence_index=sequence_index+1)
        operate_against_oracle(sequence_index==0,0,
          128'h00112233445566778899aabbccddeeff ^ sequence_index,
          256'h000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f);
    end

    if(failures) $fatal(1,"%0d AES functional mismatches",failures);
    $display("AES_encryption_decryption_0018 functional PASS"); $finish;
  end
endmodule
