`timescale 1ns/1ps
`ifndef RVX_TEST_HEX
`define RVX_TEST_HEX ""
`endif
module tb;
  localparam GPIO_WIDTH=4;
  localparam SPI_CS=2;
  reg clock=0,reset=1,halt=1,uart_rx=1,poci=0;
  reg [GPIO_WIDTH-1:0] gpio_input=4'hA;
  wire uart_tx,sclk,pico;
  wire [GPIO_WIDTH-1:0] gpio_oe,gpio_output;
  wire [SPI_CS-1:0] cs;
  integer cycles;

  rvx #(
    .MEMORY_SIZE(256),.MEMORY_INIT_FILE(`RVX_TEST_HEX),
    .GPIO_WIDTH(GPIO_WIDTH),.SPI_NUM_CHIP_SELECT(SPI_CS)
  ) dut(
    .clock(clock),.reset(reset),.halt(halt),.uart_rx(uart_rx),.uart_tx(uart_tx),
    .gpio_input(gpio_input),.gpio_oe(gpio_oe),.gpio_output(gpio_output),
    .sclk(sclk),.pico(pico),.poci(poci),.cs(cs));
  always #5 clock=~clock;

  initial begin
    repeat(5) @(posedge clock);#1;
    if(uart_tx!==1 || gpio_oe!==0 || gpio_output!==0 ||
       sclk!==0 || pico!==0 || cs!=={SPI_CS{1'b1}})
      $fatal(1,"reset outputs mismatch");

    @(negedge clock);reset=0;halt=0;
    cycles=0;
    while((gpio_oe!==4'hF || gpio_output!==4'h5) && cycles<1000) begin
      @(posedge clock);#1;cycles=cycles+1;
      if((^uart_tx===1'bx)||(^gpio_oe===1'bx)||(^gpio_output===1'bx)||
         (^sclk===1'bx)||(^pico===1'bx)||(^cs===1'bx)) begin
        $display("unknown uart=%b oe=%b out=%b sclk=%b pico=%b cs=%b",
                 uart_tx,gpio_oe,gpio_output,sclk,pico,cs);
        $fatal(1,"unknown external output");
      end
    end
    if(cycles>=1000)
      $fatal(1,"firmware did not reach GPIO through CPU/bus/peripheral path");

    // Synchronous reset clears externally visible peripheral state.
    @(negedge clock);reset=1;#2;
    if(gpio_oe!==4'hF || gpio_output!==4'h5)
      $fatal(1,"reset acted asynchronously");
    @(posedge clock);#1;
    if(gpio_oe!==0 || gpio_output!==0 || sclk!==0 || pico!==0 ||
       cs!=={SPI_CS{1'b1}} || uart_tx!==1)
      $fatal(1,"reset did not clear external state");

    $display("rvx_0004 functional PASS");
    $finish;
  end
endmodule
