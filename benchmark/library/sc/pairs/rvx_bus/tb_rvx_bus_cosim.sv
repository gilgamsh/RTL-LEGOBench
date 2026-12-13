// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// NUM_DEVICES must stay in sync with Params in rvx_bus_params.h.
`timescale 1ns/1ps

module tb_rvx_bus_cosim;
  localparam integer NUM_DEVICES = 2;

  reg                      clock;
  reg                      reset;
  reg  [31:0]              manager_rw_address;
  reg                      manager_read_request;
  reg  [31:0]              manager_write_data;
  reg  [3:0]               manager_write_strobe;
  reg                      manager_write_request;
  reg  [NUM_DEVICES*32-1:0] device_read_data;
  reg  [NUM_DEVICES-1:0]   device_read_response;
  reg  [NUM_DEVICES-1:0]   device_write_response;
  wire [31:0]              manager_read_data;
  wire                     manager_read_response;
  wire                     manager_write_response;
  wire [31:0]              device_rw_address;
  wire [NUM_DEVICES-1:0]   device_read_request;
  wire [NUM_DEVICES-1:0]   device_write_request;
  wire [31:0]              device_write_data;
  wire [3:0]               device_write_strobe;

  rvx_bus #(.NUM_DEVICES(NUM_DEVICES)) dut (
    .clock(clock),
    .reset(reset),
    .manager_rw_address(manager_rw_address),
    .manager_read_data(manager_read_data),
    .manager_read_request(manager_read_request),
    .manager_read_response(manager_read_response),
    .manager_write_data(manager_write_data),
    .manager_write_strobe(manager_write_strobe),
    .manager_write_request(manager_write_request),
    .manager_write_response(manager_write_response),
    .device_rw_address(device_rw_address),
    .device_read_data(device_read_data),
    .device_read_request(device_read_request),
    .device_read_response(device_read_response),
    .device_write_data(device_write_data),
    .device_write_strobe(device_write_strobe),
    .device_write_request(device_write_request),
    .device_write_response(device_write_response),
    .device_start_address({32'h00002000, 32'h00001000}),
    .device_region_size({32'h00002000, 32'h00001000})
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
  reg [63:0]   stim_wr;
  reg [63:0]   stim_wdata;
  reg [63:0]   stim_strobe;
  reg [127:0]  stim_devdata;
  reg [63:0]   stim_devrdresp;
  reg [63:0]   stim_devwresp;
  reg [63:0]   exp_rdata;
  reg [63:0]   exp_rresp;
  reg [63:0]   exp_wresp;
  reg [63:0]   exp_devaddr;
  reg [63:0]   exp_devrd;
  reg [63:0]   exp_devwr;
  reg [63:0]   exp_devwdata;
  reg [63:0]   exp_devstrobe;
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
    manager_rw_address = '0;
    manager_read_request = 1'b0;
    manager_write_data = '0;
    manager_write_strobe = '0;
    manager_write_request = 1'b0;
    device_read_data = '0;
    device_read_response = '0;
    device_write_response = '0;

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
      scan = $fscanf(fd_stim, "%d %h %d %d %h %h %h %h %h\n", stim_reset,
                     stim_addr, stim_rd, stim_wr, stim_wdata, stim_strobe,
                     stim_devdata, stim_devrdresp, stim_devwresp);
      if (scan != 9) begin
        break;
      end
      reset = stim_reset[0];
      manager_rw_address = stim_addr[31:0];
      manager_read_request = stim_rd[0];
      manager_write_request = stim_wr[0];
      manager_write_data = stim_wdata[31:0];
      manager_write_strobe = stim_strobe[3:0];
      device_read_data = stim_devdata[NUM_DEVICES*32-1:0];
      device_read_response = stim_devrdresp[NUM_DEVICES-1:0];
      device_write_response = stim_devwresp[NUM_DEVICES-1:0];

      @(posedge clock);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %h %h %h %h %h\n", exp_rdata, exp_rresp,
                     exp_wresp, exp_devaddr, exp_devrd, exp_devwr, exp_devwdata,
                     exp_devstrobe);
      if (scan != 8) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (manager_read_data !== exp_rdata[31:0] ||
          manager_read_response !== exp_rresp[0] ||
          manager_write_response !== exp_wresp[0] ||
          device_rw_address !== exp_devaddr[31:0] ||
          device_read_request !== exp_devrd[NUM_DEVICES-1:0] ||
          device_write_request !== exp_devwr[NUM_DEVICES-1:0] ||
          device_write_data !== exp_devwdata[31:0] ||
          device_write_strobe !== exp_devstrobe[3:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(rdata=%h rresp=%b wresp=%b rdreq=%b wrreq=%b) sc(rdata=%h rresp=%b wresp=%b rdreq=%b wrreq=%b)",
                 cycle, manager_read_data, manager_read_response,
                 manager_write_response, device_read_request,
                 device_write_request, exp_rdata[31:0], exp_rresp[0],
                 exp_wresp[0], exp_devrd[NUM_DEVICES-1:0],
                 exp_devwr[NUM_DEVICES-1:0]);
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
      $display("[rtl] RVX_BUS COSIM PASS");
    end else begin
      $display("[rtl] RVX_BUS COSIM FAIL");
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
