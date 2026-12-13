`timescale 1ns/1ps
module tb #(parameter integer DATA_WIDTH=8);
  integer vector_index;
  logic clk=0, reset=0, load_weights=0, start=0;
  logic [DATA_WIDTH-1:0] w00,w01,w10,w11,x0,x1,y0,y1;
  logic done;

  systolic_array #(.DATA_WIDTH(DATA_WIDTH)) dut(
    .clk,.reset,.load_weights,.start,.w00,.w01,.w10,.w11,.x0,.x1,.y0,.y1,.done
  );
  always #5 clk=~clk;

  function automatic [DATA_WIDTH-1:0] expected_y0(
    input logic [DATA_WIDTH-1:0] a,c,x,z
  );
    logic [2*DATA_WIDTH:0] sum;
    begin sum=a*x+c*z; expected_y0=sum[DATA_WIDTH-1:0]; end
  endfunction

  function automatic [DATA_WIDTH-1:0] expected_y1(
    input logic [DATA_WIDTH-1:0] b,d,x,z
  );
    logic [2*DATA_WIDTH:0] sum;
    begin sum=b*x+d*z; expected_y1=sum[DATA_WIDTH-1:0]; end
  endfunction

  task automatic run(
    input logic [DATA_WIDTH-1:0] a,b,c,d,x,z
  );
    integer cycles;
    logic [DATA_WIDTH-1:0] before_y0,before_y1,exp_y0,exp_y1;
    begin
      @(negedge clk);
      w00=a; w01=b; w10=c; w11=d; load_weights=1;
      @(posedge clk); #1; load_weights=0;

      @(negedge clk);
      before_y0=y0; before_y1=y1;
      w00=~a; w01=~b; w10=~c; w11=~d;
      x0=x; x1=z; start=1;
      #1;
      if (y0!==before_y0 || y1!==before_y1 || done)
        $fatal(1,"outputs/done changed without a rising edge");

      exp_y0=expected_y0(a,c,x,z);
      exp_y1=expected_y1(b,d,x,z);
      cycles=0;
      while (!done && cycles<20) begin
        @(posedge clk); #1; cycles=cycles+1;
      end
      if (!done) $fatal(1,"done timeout");
      if (y0!==exp_y0 || y1!==exp_y1)
        $fatal(1,"mismatch width=%0d got=%0d,%0d expected=%0d,%0d",DATA_WIDTH,y0,y1,exp_y0,exp_y1);

      before_y0=y0; before_y1=y1;
      @(posedge clk); #1;
      if (!done || y0!==before_y0 || y1!==before_y1)
        $fatal(1,"done or outputs did not hold while start remained high");

      @(negedge clk); start=0;
      @(posedge clk); #1;
      if (done) $fatal(1,"done did not clear after start deasserted");
    end
  endtask

  initial begin
    w00='0; w01='0; w10='0; w11='0; x0='0; x1='0;
    #2; reset=1; #1;
    if (y0!=='0 || y1!=='0 || done!==1'b0)
      $fatal(1,"asynchronous reset did not clear outputs and done");
    repeat(2) @(posedge clk);
    @(negedge clk); reset=0;

    run(1,1,1,1,2,3);
    run(2,3,4,5,6,7);
    run(0,0,0,0,10,20);
    run(100,150,200,250,8,3);
    run({DATA_WIDTH{1'b1}},{DATA_WIDTH{1'b1}},
        {DATA_WIDTH{1'b1}},{DATA_WIDTH{1'b1}},
        {DATA_WIDTH{1'b1}},{DATA_WIDTH{1'b1}});
    for (vector_index=0; vector_index<8; vector_index=vector_index+1)
      run($urandom,$urandom,$urandom,$urandom,$urandom,$urandom);

    #2; reset=1; #1;
    if (y0!=='0 || y1!=='0 || done!==1'b0)
      $fatal(1,"asynchronous reset failed after computation");
    $display("systolic_array_0001 functional PASS width=%0d",DATA_WIDTH);
    $finish;
  end
endmodule
