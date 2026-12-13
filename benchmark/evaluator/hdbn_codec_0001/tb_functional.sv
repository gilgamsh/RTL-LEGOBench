module tb;
  parameter integer TYPE=3;
  parameter integer ACTIVE=1;
  localparam logic ACTIVE_STATE=(ACTIVE!=0);
  localparam logic INACTIVE_STATE=!ACTIVE_STATE;
  logic reset_in=0, clk_in=0, clk_enable_in=0, data_in=0, output_gate_in=1;
  logic p_out,n_out,p_in=INACTIVE_STATE,n_in=INACTIVE_STATE,data_out,code_error_out;
  logic bits[0:31]; integer symbols[0:31];
  integer length,cycle,index;
  logic saved_p,saved_n,saved_data,saved_error;
  hdbn_top #(.encoder_type(TYPE),.pulse_active_state(ACTIVE_STATE)) dut(.*);
  always #5 clk_in=~clk_in;

  task automatic drive_symbol(input integer symbol);
    begin
      if(symbol>0) begin p_in=ACTIVE_STATE; n_in=INACTIVE_STATE; end
      else if(symbol<0) begin p_in=INACTIVE_STATE; n_in=ACTIVE_STATE; end
      else begin p_in=INACTIVE_STATE; n_in=INACTIVE_STATE; end
    end
  endtask

  task automatic check_symbol(input integer symbol);
    logic expected_p,expected_n;
    begin
      expected_p=INACTIVE_STATE; expected_n=INACTIVE_STATE;
      if(symbol>0) expected_p=ACTIVE_STATE;
      else if(symbol<0) expected_n=ACTIVE_STATE;
      if(p_out!==expected_p || n_out!==expected_n)
        $fatal(1,"TYPE=%0d encoder symbol got=%b%b expected=%b%b",TYPE,p_out,n_out,expected_p,expected_n);
    end
  endtask

  initial begin
    #1 reset_in=1; #1;
    if(p_out!==INACTIVE_STATE || n_out!==INACTIVE_STATE || data_out!==0 || code_error_out!==0)
      $fatal(1,"TYPE=%0d asynchronous reset failed",TYPE);
    @(negedge clk_in); reset_in=0;

    // Disabled clocks must neither accept input nor advance either pipeline.
    data_in=1; drive_symbol(1); repeat(8) begin @(posedge clk_in); #1;
      if(p_out!==INACTIVE_STATE || n_out!==INACTIVE_STATE || data_out!==0 || code_error_out!==0)
        $fatal(1,"TYPE=%0d clock-enable hold failed",TYPE);
    end

    if(TYPE==3) begin
      length=12;
      bits[0]=1;bits[1]=0;bits[2]=0;bits[3]=0;bits[4]=0;bits[5]=1;
      bits[6]=1;bits[7]=0;bits[8]=0;bits[9]=0;bits[10]=0;bits[11]=1;
      symbols[0]=1;symbols[1]=0;symbols[2]=0;symbols[3]=0;symbols[4]=1;symbols[5]=-1;
      symbols[6]=1;symbols[7]=-1;symbols[8]=0;symbols[9]=0;symbols[10]=-1;symbols[11]=1;
    end else begin
      length=8;
      bits[0]=0;bits[1]=0;bits[2]=0;bits[3]=1;bits[4]=0;bits[5]=0;bits[6]=0;bits[7]=1;
      symbols[0]=1;symbols[1]=0;symbols[2]=1;symbols[3]=-1;
      symbols[4]=1;symbols[5]=0;symbols[6]=1;symbols[7]=-1;
    end

    clk_enable_in=1;
    for(cycle=0;cycle<length+5;cycle=cycle+1) begin
      if(cycle==3) begin
        clk_enable_in=0; saved_p=p_out;saved_n=n_out;saved_data=data_out;saved_error=code_error_out;
        repeat(3) begin @(posedge clk_in); #1;
          if(p_out!==saved_p || n_out!==saved_n || data_out!==saved_data || code_error_out!==saved_error)
            $fatal(1,"TYPE=%0d pipeline advanced while disabled",TYPE);
        end
        clk_enable_in=1;
      end
      if(cycle<length) begin data_in=bits[cycle];drive_symbol(symbols[cycle]); end
      else begin data_in=0;drive_symbol(0); end
      @(posedge clk_in); #1;
      if(cycle>=5 && cycle-5<length) begin
        check_symbol(symbols[cycle-5]);
        if(data_out!==bits[cycle-5])
          $fatal(1,"TYPE=%0d decoder latency/data mismatch index=%0d",TYPE,cycle-5);
      end
      if(cycle<length && code_error_out!==0) $fatal(1,"TYPE=%0d valid stream flagged error",TYPE);
    end

    output_gate_in=0; #1; check_symbol(0); output_gate_in=1;

    // Mid-cycle reset clears every observable state asynchronously.
    @(negedge clk_in); #2 reset_in=1; #1;
    if(data_out!==0 || code_error_out!==0) $fatal(1,"TYPE=%0d decoder reset failed",TYPE);
    check_symbol(0); reset_in=0;

    // Simultaneous active pulses are always illegal.
    p_in=ACTIVE_STATE;n_in=ACTIVE_STATE;data_in=0;@(posedge clk_in);#1;
    if(code_error_out!==1) $fatal(1,"TYPE=%0d simultaneous pulse not detected",TYPE);

    // Same-polarity adjacent pulses are an illegal violation.
    reset_in=1;#1;reset_in=0;drive_symbol(1);@(posedge clk_in);#1;
    drive_symbol(1);@(posedge clk_in);#1;
    if(code_error_out!==1) $fatal(1,"TYPE=%0d illegal violation not detected",TYPE);

    // A missing substitution after TYPE+1 zeros is an error.
    reset_in=1;#1;reset_in=0;drive_symbol(1);@(posedge clk_in);#1;
    drive_symbol(0);
    for(index=0;index<TYPE+1;index=index+1) @(posedge clk_in);
    #1;if(code_error_out!==1) $fatal(1,"TYPE=%0d excessive zero run not detected",TYPE);
    $display("hdbn_codec_0001 functional PASS"); $finish;
  end
endmodule
