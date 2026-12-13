module tb_parameterized;
  parameter integer R=4,C=4,NBWC=2,S=4,E=4,NBWE=2;
  logic clk=0,rst_async_n=0;
  logic [NBWC-1:0] i_col_sel;
  logic [R*C-1:0] i_en_overflow;
  logic [R*C*E-1:0] i_event;
  logic [C*S-1:0] i_data;
  logic [R-1:0] i_bypass;
  logic [NBWE-1:0] i_raddr;
  logic [S-1:0] o_data;
  integer col;
  event_array #(.NS_ROWS(R),.NS_COLS(C),.NBW_COL(NBWC),.NBW_STR(S),.NS_EVT(E),.NBW_EVT(NBWE)) dut(.*);
  always #5 clk=~clk;
  initial begin
    i_col_sel=0;i_en_overflow=0;i_event=0;i_data=0;i_bypass={R{1'b1}};i_raddr=0;
    #1 rst_async_n=1;
    for(col=0;col<C;col=col+1)
      i_data[C*S-col*S-1-:S]=col+1;
    for(col=0;col<C;col=col+1) begin
      i_col_sel=col[NBWC-1:0]; #1;
      if(o_data!==(col+1)) $fatal(1,"parameterized column %0d got=%h",col,o_data);
    end
    $display("event parameter set PASS"); $finish;
  end
endmodule
