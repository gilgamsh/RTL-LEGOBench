// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// CLOCK_FREQUENCY and UART_BAUD_RATE must stay in sync with Params in
// rvx_uart_params.h.
`timescale 1ns/1ps

module tb_rvx_uart_cosim;
  localparam integer CLOCK_FREQUENCY = 500;
  localparam integer UART_BAUD_RATE  = 100;

  reg          clock;
  reg          reset;
  reg  [4:0]   rw_address;
  reg          read_request;
  reg  [7:0]   write_data;
  reg          write_request;
  reg          uart_rx;
  reg          uart_irq_response;
  wire [31:0]  read_data;
  wire         read_response;
  wire         write_response;
  wire         uart_tx;
  wire         uart_irq;

  rvx_uart #(
    .CLOCK_FREQUENCY(CLOCK_FREQUENCY),
    .UART_BAUD_RATE(UART_BAUD_RATE)
  ) dut (
    .clock(clock),
    .reset(reset),
    .rw_address(rw_address),
    .read_data(read_data),
    .read_request(read_request),
    .read_response(read_response),
    .write_data(write_data),
    .write_request(write_request),
    .write_response(write_response),
    .uart_rx(uart_rx),
    .uart_tx(uart_tx),
    .uart_irq(uart_irq),
    .uart_irq_response(uart_irq_response)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_addr;
  reg [63:0]   stim_rd;
  reg [63:0]   stim_wdata;
  reg [63:0]   stim_wr;
  reg [63:0]   stim_rx;
  reg [63:0]   stim_irq_resp;
  reg [63:0]   exp_rdata;
  reg [63:0]   exp_rresp;
  reg [63:0]   exp_wresp;
  reg [63:0]   exp_tx;
  reg [63:0]   exp_irq;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  initial begin
    clock = 1'b0;
    forever #5 clock = ~clock;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    reset = 1'b0;
    rw_address = '0;
    read_request = 1'b0;
    write_data = '0;
    write_request = 1'b0;
    uart_rx = 1'b1;
    uart_irq_response = 1'b0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clock);
      scan = $fscanf(fd_stim, "%d %h %d %h %d %d %d\n", stim_reset, stim_addr,
                     stim_rd, stim_wdata, stim_wr, stim_rx, stim_irq_resp);
      if (scan != 7) begin
        break;
      end
      reset = stim_reset[0];
      rw_address = stim_addr[4:0];
      read_request = stim_rd[0];
      write_data = stim_wdata[7:0];
      write_request = stim_wr[0];
      uart_rx = stim_rx[0];
      uart_irq_response = stim_irq_resp[0];

      @(posedge clock);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %d\n", exp_rdata, exp_rresp, exp_wresp,
                     exp_tx, exp_irq);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (read_data !== exp_rdata[31:0] || read_response !== exp_rresp[0] ||
          write_response !== exp_wresp[0] || uart_tx !== exp_tx[0] ||
          uart_irq !== exp_irq[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(rdata=%h rresp=%b wresp=%b tx=%b irq=%b) sc(rdata=%h rresp=%b wresp=%b tx=%b irq=%b)",
                 cycle, read_data, read_response, write_response, uart_tx, uart_irq,
                 exp_rdata[31:0], exp_rresp[0], exp_wresp[0], exp_tx[0], exp_irq[0]);
      end
      cycle = cycle + 1;
    end

    $fclose(fd_stim);
    $fclose(fd_exp);
    $display("[rtl] compared %0d cycles, %0d mismatch(es)", cycle, mismatches);
    if (cycle == 0) begin
      $display("[rtl] COSIM FAIL: no stimulus consumed");
      $fatal(1);
    end
    if (mismatches == 0) begin
      $display("[rtl] RVX_UART COSIM PASS");
    end else begin
      $display("[rtl] RVX_UART COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #5000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
