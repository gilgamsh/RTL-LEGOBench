module tb_loopback;
  parameter integer TYPE=3;
  parameter integer ACTIVE=1;
  localparam logic ACTIVE_STATE=(ACTIVE!=0);
  logic reset_in=1,clk_in=0,clk_enable_in=0,data_in=0,output_gate_in=1;
  logic p_out,n_out,data_out,code_error_out;
  wire p_in=p_out;
  wire n_in=n_out;
  logic history[0:511];
  logic [15:0] lfsr=16'h1;
  integer cycle;
  hdbn_top #(.encoder_type(TYPE),.pulse_active_state(ACTIVE_STATE)) dut(.*);
  always #5 clk_in=~clk_in;
  initial begin
    repeat(2) @(posedge clk_in); reset_in=0;clk_enable_in=1;
    for(cycle=0;cycle<256;cycle=cycle+1) begin
      // Seed both substitution forms, then use a deterministic pseudo-random stream.
      if(cycle<12) begin
        case(cycle)
          0,5,6,11: data_in=1;
          default: data_in=0;
        endcase
      end else begin
        data_in=lfsr[0];
        lfsr={lfsr[0]^lfsr[2]^lfsr[3]^lfsr[5],lfsr[15:1]};
      end
      history[cycle]=data_in;
      @(posedge clk_in); #1;
      if(cycle>=11 && data_out!==history[cycle-11])
        $fatal(1,"TYPE=%0d loopback mismatch cycle=%0d got=%b expected=%b",TYPE,cycle,data_out,history[cycle-11]);
      if(code_error_out!==0) $fatal(1,"TYPE=%0d valid loopback flagged error cycle=%0d",TYPE,cycle);
    end
    $display("hdbn TYPE=%0d random loopback PASS",TYPE);$finish;
  end
endmodule
