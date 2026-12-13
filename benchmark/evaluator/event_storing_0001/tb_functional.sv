module tb;
  localparam R=2,C=2,E=2,S=2;
  logic clk=0,rst_async_n=1; logic [0:0] i_col_sel; logic [3:0] i_en_overflow;
  logic [7:0] i_event; logic [3:0] i_data; logic [1:0] i_bypass; logic [0:0] i_raddr; logic [1:0] o_data;
  integer count,row_index,col_index,event_index,bit_index,repeat_index;
  event_array #(.NS_ROWS(R),.NS_COLS(C),.NBW_COL(1),.NBW_STR(S),.NS_EVT(E),.NBW_EVT(1)) dut(.*);
  always #5 clk=~clk;

  task automatic send_event(input logic[7:0] mask);
    begin
      @(negedge clk); i_event=mask;
      @(negedge clk); i_event='0;
    end
  endtask

  task automatic check_value(input logic[1:0] value,input string label_text);
    begin #1; if(o_data!==value) $fatal(1,"%s got=%h expected=%h",label_text,o_data,value); end
  endtask

  initial begin
    i_col_sel=0;i_en_overflow=0;i_event=0;i_data=4'b01_10;i_bypass=0;i_raddr=0;
    #1 rst_async_n=0; #1; check_value(0,"async reset"); rst_async_n=1;

    // All rows bypassed: MSB-first input words and column selection.
    i_bypass=2'b11; i_col_sel=0; check_value(1,"input column 0");
    i_col_sel=1; check_value(2,"input column 1");

    // Event chunks are MSB-first. Cell (0,0), address 0 is overall bit 6.
    i_bypass=2'b10; i_col_sel=0; i_raddr=0;
    send_event(8'b0100_0000); check_value(1,"row0 col0 addr0 packing");

    // Cell (0,1), address 1 is overall bit 5.
    i_col_sel=1; i_raddr=1;
    send_event(8'b0010_0000); check_value(1,"row0 col1 addr1 packing");

    // Cell (1,1), address 0 is overall bit 0; bypass bit 1 selects row 1.
    i_bypass=2'b01; i_col_sel=1; i_raddr=0;
    send_event(8'b0000_0001); send_event(8'b0000_0001);
    check_value(2,"row1 mapping");
    i_bypass=2'b00; check_value(2,"downstream row priority");

    // Cell (0,0) saturates at 3, then wraps only when overflow bit 0 is set.
    i_bypass=2'b10; i_col_sel=0; i_raddr=0;
    for(count=0;count<4;count=count+1) send_event(8'b0100_0000);
    check_value(3,"saturating counter");
    i_en_overflow=4'b0001; send_event(8'b0100_0000); check_value(0,"wrapping counter");

    // Exercise every cell/event slice with a distinct modulo-4 count.
    rst_async_n=0; #1; rst_async_n=1; i_en_overflow='1;
    for(bit_index=0;bit_index<8;bit_index=bit_index+1)
      for(repeat_index=0;repeat_index<bit_index+1;repeat_index=repeat_index+1)
        send_event(8'b0000_0001 << bit_index);
    for(row_index=0;row_index<R;row_index=row_index+1)
      for(col_index=0;col_index<C;col_index=col_index+1)
        for(event_index=0;event_index<E;event_index=event_index+1) begin
          bit_index=R*C*E-(row_index*C+col_index)*E-E+event_index;
          i_bypass='1; i_bypass[row_index]=0;
          i_col_sel=col_index; i_raddr=event_index;
          check_value((bit_index+1)&3,"complete cell/event mapping");
        end

    // Mid-cycle active-low reset clears every cell immediately.
    @(negedge clk); #2 rst_async_n=0; #1; check_value(0,"mid-cycle reset");
    $display("event_storing_0001 functional PASS"); $finish;
  end
endmodule
