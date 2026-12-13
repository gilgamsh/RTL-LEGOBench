`timescale 1ns/1ps
module tb;
  logic clk=0,reset_in=1,enable_in=0,dstrb_in=0;
  logic signed [11:0] din_in=0;
  logic [3:0] rlen_out,size_out;
  logic signed [11:0] amp_out;
  logic douten_out,bstart_out;
  integer failures=0,cycle,i,ref_pos,ref_zero;
  reg exp_valid[0:255];
  reg [3:0] exp_rlen[0:255],exp_size[0:255];
  reg signed [11:0] exp_amp[0:255];
  reg exp_dc[0:255];

  jpeg_runlength_enc dut(
    .clk_in(clk),.reset_in(reset_in),.enable_in(enable_in),
    .dstrb_in(dstrb_in),.din_in(din_in),.rlen_out(rlen_out),
    .size_out(size_out),.amp_out(amp_out),.douten_out(douten_out),
    .bstart_out(bstart_out));
  always #5 clk=~clk;

  function automatic [3:0] size_of(input integer value);
    integer magnitude,bits;
    begin
      magnitude=value<0?-value:value;bits=0;
      while(magnitude!=0) begin bits=bits+1;magnitude=magnitude>>1;end
      size_of=bits[3:0];
    end
  endfunction

  task automatic check_due(input integer index);
    begin
      if(douten_out!==exp_valid[index]) begin
        $display("valid mismatch cycle=%0d got=%b expected=%b",index,douten_out,exp_valid[index]);
        failures=failures+1;
      end else if(exp_valid[index] &&
          ({rlen_out,size_out,amp_out,bstart_out} !==
           {exp_rlen[index],exp_size[index],exp_amp[index],exp_dc[index]})) begin
        $display("event mismatch cycle=%0d got r=%0d s=%0d a=%0d dc=%b expected r=%0d s=%0d a=%0d dc=%b",
          index,rlen_out,size_out,amp_out,bstart_out,
          exp_rlen[index],exp_size[index],exp_amp[index],exp_dc[index]);
        failures=failures+1;
      end
    end
  endtask

  task automatic feed(input integer value,input bit block_start);
    integer due;
    begin
      due=cycle+4;
      exp_valid[due]=0;exp_rlen[due]=0;exp_size[due]=0;exp_amp[due]=0;exp_dc[due]=0;
      if(block_start) begin
        ref_pos=0;ref_zero=0;
        exp_valid[due]=1;exp_size[due]=size_of(value);
        exp_amp[due]=value;exp_dc[due]=1;
      end else begin
        ref_pos=ref_pos+1;
        if(value==0) begin
          ref_zero=ref_zero+1;
          if(ref_zero==16) begin
            exp_valid[due]=1;exp_rlen[due]=15;ref_zero=0;
          end else if(ref_pos==63 && ref_zero>0) begin
            exp_valid[due]=1;ref_zero=0;
          end
        end else begin
          exp_valid[due]=1;exp_rlen[due]=ref_zero;
          exp_size[due]=size_of(value);exp_amp[due]=value;ref_zero=0;
        end
      end
      @(negedge clk);dstrb_in=block_start;din_in=value;
      @(posedge clk);#1;check_due(cycle);cycle=cycle+1;
      dstrb_in=0;
    end
  endtask

  initial begin
    for(i=0;i<256;i=i+1) begin
      exp_valid[i]=0;exp_rlen[i]=0;exp_size[i]=0;exp_amp[i]=0;exp_dc[i]=0;
    end
    repeat(2) @(posedge clk);#1;
    if({rlen_out,size_out,amp_out,douten_out,bstart_out}!=='0)
      failures=failures+1;
    reset_in=0;enable_in=1;cycle=0;ref_pos=0;ref_zero=0;

    feed(42,1);
    feed(0,0);feed(0,0);feed(15,0);
    feed(0,0);feed(-5,0);
    for(i=6;i<=21;i=i+1) feed(0,0);
    feed(7,0);
    for(i=23;i<=63;i=i+1) feed(0,0);
    // Keep the input stream continuous while the final block events drain.
    feed(-2048,1);feed(1,0);feed(-1,0);feed(3,0);

    // EOB from coefficient 63 is visible now; reset is synchronous.
    @(negedge clk);reset_in=1;#2;
    check_due(cycle-1);
    @(posedge clk);#1;
    if({rlen_out,size_out,amp_out,douten_out,bstart_out}!=='0)
      failures=failures+1;

    // Clock enable freezes all five stages.
    @(negedge clk);reset_in=0;enable_in=1;dstrb_in=1;din_in=12'sd9;
    @(posedge clk);#1;dstrb_in=0;
    @(negedge clk);enable_in=0;din_in=0;
    repeat(3) begin
      @(posedge clk);#1;
      if(douten_out!==0) failures=failures+1;
    end
    @(negedge clk);enable_in=1;
    repeat(4) @(posedge clk);#1;
    if(!douten_out || rlen_out!==0 || size_out!==4 || amp_out!==9 || !bstart_out)
      failures=failures+1;

    if(failures) $fatal(1,"%0d JPEG RLE failures",failures);
    $display("jpeg_runlength_enc_0001 functional PASS");
    $finish;
  end
endmodule
