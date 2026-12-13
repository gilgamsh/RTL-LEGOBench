module tb #(parameter integer WIDTH=8);
  logic clk=0,rst=1,start_key_check=0,key_valid,done_key_check,done_encryption;
  logic [WIDTH-1:0] candidate_e,totient,plaintext,modulus,ciphertext;
  integer failures=0,i;
  crypto_accelerator #(.WIDTH(WIDTH)) dut(.*);
  always #5 clk=~clk;

  function automatic integer gcd_ref(input integer a,input integer b);
    integer t;
    begin
      while(b!=0) begin t=a%b;a=b;b=t;end
      gcd_ref=a;
    end
  endfunction

  function automatic [WIDTH-1:0] powmod(
      input [WIDTH-1:0] base,
      input [WIDTH-1:0] exponent,
      input [WIDTH-1:0] mod_value);
    longint unsigned acc,x,n,m;
    begin
      m=mod_value;
      if(m==0) powmod='0;
      else begin
        acc=1%m;x=base%m;n=exponent;
        while(n!=0) begin
          if(n[0]) acc=(acc*x)%m;
          x=(x*x)%m;
          n=n>>1;
        end
        powmod=acc[WIDTH-1:0];
      end
    end
  endfunction

  task automatic run(
      input [WIDTH-1:0] e,
      input [WIDTH-1:0] t,
      input [WIDTH-1:0] p,
      input [WIDTH-1:0] m);
    integer cycles;
    reg expected_valid;
    reg [WIDTH-1:0] expected_cipher;
    begin
      expected_valid=(gcd_ref(e,t)==1);
      expected_cipher=(expected_valid && m!=0)?powmod(p,e,m):0;
      @(negedge clk);
      candidate_e=e;totient=t;plaintext=p;modulus=m;start_key_check=1;
      @(posedge clk);#1;
      start_key_check=0;
      // Inputs are sampled with start and may change while the operation runs.
      candidate_e=0;totient=0;plaintext=0;modulus=0;
      cycles=0;
      while(!(done_key_check && done_encryption) && cycles<5000) begin
        @(posedge clk);#1;cycles=cycles+1;
        if(done_key_check && !done_encryption && key_valid!==expected_valid)
          failures=failures+1;
      end
      if(cycles>=5000 || key_valid!==expected_valid ||
         ciphertext!==expected_cipher || !done_key_check || !done_encryption) begin
        $display("case mismatch W=%0d e=%0d t=%0d p=%0d m=%0d key=%b/%b cipher=%0d/%0d",
                 WIDTH,e,t,p,m,key_valid,expected_valid,ciphertext,expected_cipher);
        failures=failures+1;
      end
      @(posedge clk);#1;
    end
  endtask

  task automatic run_held_start;
    integer cycles;
    begin
      @(negedge clk);
      candidate_e=3;totient=10;plaintext=7;modulus=11;start_key_check=1;
      cycles=0;
      @(posedge clk);#1;
      while(!(done_key_check&&done_encryption)&&cycles<5000) begin
        @(posedge clk);#1;cycles=cycles+1;
      end
      repeat(3) begin
        @(posedge clk);#1;
        if(!done_key_check || !done_encryption || !key_valid || ciphertext!==2)
          failures=failures+1;
      end
      @(negedge clk);start_key_check=0;
      repeat(2) @(posedge clk);#1;
      if(done_key_check || done_encryption || key_valid || ciphertext!==0)
        failures=failures+1;
    end
  endtask

  initial begin
    candidate_e=0;totient=0;plaintext=0;modulus=0;
    repeat(2) @(posedge clk);rst=0;
    run(3,10,7,11);
    run(5,12,9,13);
    run(4,10,7,11);
    run(0,0,5,7);
    run(0,1,5,7);
    run(3,10,7,0);
    run({WIDTH{1'b1}},{WIDTH{1'b1}},{WIDTH{1'b1}},{WIDTH{1'b1}});
    for(i=0;i<50;i=i+1)
      run($urandom,$urandom,$urandom,($urandom % ((1<<WIDTH)-1))+1);
    run_held_start();

    // Reset is synchronous: a completed nonzero result holds before the edge.
    @(negedge clk);
    candidate_e=3;totient=10;plaintext=7;modulus=11;start_key_check=1;
    while(!(done_key_check&&done_encryption)) begin @(posedge clk);#1;end
    @(negedge clk);rst=1;#2;
    if(!done_key_check || !done_encryption || !key_valid || ciphertext!==2)
      failures=failures+1;
    @(posedge clk);#1;
    if(done_key_check || done_encryption || key_valid || ciphertext!==0)
      failures=failures+1;

    if(failures) $fatal(1,"%0d gcd_0007 failures",failures);
    $display("gcd_0007 functional PASS WIDTH=%0d",WIDTH);
    $finish;
  end
endmodule
