`timescale 1ns/1ps
module tb;
  localparam GPIO_WIDTH=4;
  localparam SPI_CS=2;
  reg clock=0,reset=1,halt=1,uart_rx=1,poci=0;
  reg [GPIO_WIDTH-1:0] gpio_input=4'hA;
  wire uart_tx,sclk,pico;
  wire [GPIO_WIDTH-1:0] gpio_oe,gpio_output;
  wire [SPI_CS-1:0] cs;

  rvx #(
    .MEMORY_SIZE(256),.MEMORY_INIT_FILE(""),
    .GPIO_WIDTH(GPIO_WIDTH),.SPI_NUM_CHIP_SELECT(SPI_CS)
  ) dut(
    .clock(clock),.reset(reset),.halt(halt),.uart_rx(uart_rx),.uart_tx(uart_tx),
    .gpio_input(gpio_input),.gpio_oe(gpio_oe),.gpio_output(gpio_output),
    .sclk(sclk),.pico(pico),.poci(poci),.cs(cs));
always #5 clock = ~clock;
  initial begin
    repeat(2) @(posedge clock); #1;
    if (uart_tx !== 1 || gpio_oe !== 0 || gpio_output !== 0 ||
        sclk !== 0 || pico !== 0 || cs !== {SPI_CS{1'b1}}) $fatal(1,"reset peripherals");
    // Keep the CPU halted; peripherals must hold their public idle levels.
    @(negedge clock); reset=0; halt=1;
    repeat(4) @(posedge clock); #1;
    if (uart_tx !== 1 || gpio_oe !== 0 || gpio_output !== 0 ||
        sclk !== 0 || cs !== {SPI_CS{1'b1}}) $fatal(1,"halted peripheral idle");
    $display("rvx_0004 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
