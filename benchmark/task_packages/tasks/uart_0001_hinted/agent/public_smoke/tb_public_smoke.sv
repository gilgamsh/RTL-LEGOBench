`timescale 1ns/1ps
module tb;
  parameter integer BAUD_DIV=1;
  logic clk=0,rstn=0,o_tx,i_rx=1,lpbk=1,brk=0,txen=0,rxen=0,txrst=0,rxrst=0,dv=0,ready=0;
  logic [15:0] baud=BAUD_DIV; logic [1:0] parity=0; logic frame=0; logic [7:0] din=0,dout;
  logic oren,odv,txs,rxs,rb,pe,fe;
  uart_top dut(.clk,.rstn,.o_tx,.i_rx,.i_baudrate(baud),.i_parity_mode(parity),.i_frame_mode(frame),.i_lpbk_mode_en(lpbk),.i_tx_break_en(brk),.i_tx_en(txen),.i_rx_en(rxen),.i_tx_rst(txrst),.i_rx_rst(rxrst),.i_data(din),.i_data_valid(dv),.o_ready(oren),.o_data(dout),.o_data_valid(odv),.i_ready(ready),.o_tx_state(txs),.o_rx_state(rxs),.o_rx_break(rb),.o_parity_err(pe),.o_frame_err(fe));
  always #5 clk=~clk;
    initial begin
    #1 rstn=1; #1 rstn=0; #1;
    if (o_tx !== 1 || txs !== 0 || rxs !== 0) $fatal(1,"reset");
    @(negedge clk); rstn=1; txen=1; rxen=1;
    wait(oren === 1);
    @(negedge clk); din=8'h69; dv=1;
    @(negedge clk); dv=0;
    wait(odv === 1); #1;
    if (dout !== 8'h69 || {rb,pe,fe} !== 0) $fatal(1,"8N1 loopback");
    @(negedge clk); ready=1;
    @(posedge clk); #1; if (odv !== 0) $fatal(1,"receive handshake");
    $display("uart_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
