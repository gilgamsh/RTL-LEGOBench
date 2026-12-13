// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness: replays the stimulus produced by the M_P companion
// against the frozen RTL and requires the two to agree cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// The harness owns the same rvx_ram model the SystemC side owns, so the hart is
// closed-loop on both sides: the memory answers the DUT's own requests and the
// only thing shared is the stimulus.  Compared every cycle are the five bus
// outputs, the interrupt response lines, the PC, x1..x31 and the trap CSRs.
// Reading the register file and the CSRs hierarchically is what turns this from
// a bus-timing check into an architectural one; the frozen RTL itself is never
// touched.
//
// Inputs are driven at a clk negedge, registers commit at the next posedge and
// the comparison happens at posedge+1ns, matching the SystemC sampling point.
`timescale 1ns/1ps

module tb_rvx_core_cosim;
  localparam integer MEMORY_WORDS    = 2048;
  localparam integer OBSERVED_FIELDS = 51;

  reg          clock;
  reg          reset;
  reg          halt;
  reg          irq_external;
  reg          irq_timer;
  reg          irq_software;
  reg  [15:0]  irq_fast;
  reg  [63:0]  rtc;

  wire [31:0]  rw_address;
  reg  [31:0]  read_data;
  wire         read_request;
  reg          read_response;
  wire [31:0]  write_data;
  wire [3:0 ]  write_strobe;
  wire         write_request;
  reg          write_response;
  wire         irq_external_response;
  wire         irq_timer_response;
  wire         irq_software_response;
  wire [15:0]  irq_fast_response;

  rvx_core #(
    .BOOT_ADDRESS(32'h00000000)
  ) dut (
    .clock(clock),
    .reset(reset),
    .halt(halt),
    .rw_address(rw_address),
    .read_data(read_data),
    .read_request(read_request),
    .read_response(read_response),
    .write_data(write_data),
    .write_strobe(write_strobe),
    .write_request(write_request),
    .write_response(write_response),
    .irq_external(irq_external),
    .irq_external_response(irq_external_response),
    .irq_timer(irq_timer),
    .irq_timer_response(irq_timer_response),
    .irq_software(irq_software),
    .irq_software_response(irq_software_response),
    .irq_fast(irq_fast),
    .irq_fast_response(irq_fast_response),
    .real_time_clock(rtc)
  );

  // ------------------------------------------------------------------ memory
  // Frozen rvx_ram semantics: registered read data and responses, byte-strobed
  // writes, out-of-range accesses read zero and are dropped.
  reg [31:0] mem [0:MEMORY_WORDS-1];
  reg        mem_reset_reg = 1'b1;
  wire       mem_reset_internal = reset | mem_reset_reg;
  wire       mem_invalid = (rw_address >= 32'd8192);

  always @(posedge clock) mem_reset_reg <= reset;

  always @(posedge clock) begin
    if (mem_reset_internal | mem_invalid)
      read_data <= 32'h00000000;
    else
      read_data <= mem[rw_address[12:2]];
  end

  always @(posedge clock) begin
    if (mem_reset_internal) begin
      read_response  <= 1'b0;
      write_response <= 1'b0;
    end else begin
      read_response  <= read_request;
      write_response <= write_request;
    end
  end

  always @(posedge clock) begin
    if (write_request && !mem_invalid) begin
      if (write_strobe[0]) mem[rw_address[12:2]][7:0]   <= write_data[7:0];
      if (write_strobe[1]) mem[rw_address[12:2]][15:8]  <= write_data[15:8];
      if (write_strobe[2]) mem[rw_address[12:2]][23:16] <= write_data[23:16];
      if (write_strobe[3]) mem[rw_address[12:2]][31:24] <= write_data[31:24];
    end
  end

  // --------------------------------------------------------------- stimulus
  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  integer      image_words;
  integer      num_cycles;
  integer      i;
  reg [1023:0] linebuf;
  reg [31:0]   img_addr;
  reg [31:0]   img_data;
  reg [31:0]   exp [0:OBSERVED_FIELDS-1];
  reg [31:0]   got [0:OBSERVED_FIELDS-1];
  reg [31:0]   field_tmp;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  task apply_stim;
    begin
      scan = $fscanf(fd_stim, "%d %d %d %d %d %h %h",
                     reset, halt, irq_external, irq_timer, irq_software,
                     irq_fast, rtc);
    end
  endtask

  initial begin
    clock = 1'b0;
    forever #5 clock = ~clock;
  end

  initial begin
    for (i = 0; i < MEMORY_WORDS; i = i + 1) mem[i] = 32'h00000013;
    read_data = 32'h00000000;
    read_response = 1'b0;
    write_response = 1'b0;
    reset = 1'b1;
    halt = 1'b0;
    irq_external = 1'b0;
    irq_timer = 1'b0;
    irq_software = 1'b0;
    irq_fast = 16'h0000;
    rtc = 64'h0000000000000000;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $fatal(1);
    end

    fd_stim = $fopen(stim_file, "r");
    fd_exp  = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $fatal(1);
    end

    // Program image: "# image <N>" then N "<addr> <data>" lines.
    scan = $fgets(linebuf, fd_stim);
    scan = $sscanf(linebuf, "# image %d", image_words);
    for (i = 0; i < image_words; i = i + 1) begin
      scan = $fscanf(fd_stim, "%h %h\n", img_addr, img_data);
      mem[img_addr[12:2]] = img_data;
    end
    scan = $fgets(linebuf, fd_stim);
    scan = $sscanf(linebuf, "# cycles %d", num_cycles);
    scan = $fgets(linebuf, fd_exp);
    scan = $sscanf(linebuf, "# cycles %d", i);
    if (i != num_cycles) begin
      $display("COSIM ERROR: expectation file has %0d cycles, stimulus has %0d",
               i, num_cycles);
      $fatal(1);
    end

    // Prime cycle 0 before the first posedge so the hart never clocks an X.
    apply_stim;

    cycle = 0;
    mismatches = 0;
    while (cycle < num_cycles) begin
      @(posedge clock);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h %h", exp[0], exp[1], exp[2],
                     exp[3], exp[4], exp[5], exp[6], exp[7]);
      got[0] = rw_address;
      got[1] = {31'b0, read_request};
      got[2] = read_data;
      got[3] = {31'b0, read_response};
      got[4] = write_data;
      got[5] = {28'b0, write_strobe};
      got[6] = {31'b0, write_request};
      got[7] = {31'b0, write_response};
      scan = $fscanf(fd_exp, "%h", exp[8]);
      got[8] = dut.program_counter;
      for (i = 1; i < 32; i = i + 1) begin
        scan = $fscanf(fd_exp, "%h", field_tmp);
        exp[8+i] = field_tmp;
        got[8+i] = dut.integer_file[i];
      end
      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h", exp[40], exp[41], exp[42],
                     exp[43], exp[44], exp[45], exp[46]);
      got[40] = dut.csr_mstatus;
      got[41] = dut.csr_mie;
      got[42] = dut.csr_mtvec;
      got[43] = dut.csr_mepc;
      got[44] = dut.csr_mcause;
      got[45] = dut.csr_mtval;
      got[46] = dut.csr_mscratch;
      scan = $fscanf(fd_exp, "%h %h %h %h", exp[47], exp[48], exp[49], exp[50]);
      got[47] = {31'b0, irq_external_response};
      got[48] = {31'b0, irq_timer_response};
      got[49] = {31'b0, irq_software_response};
      got[50] = {16'b0, irq_fast_response};

      for (i = 0; i < OBSERVED_FIELDS; i = i + 1) begin
        if (got[i] !== exp[i]) begin
          mismatches = mismatches + 1;
          if (mismatches < 20)
            $display("COSIM MISMATCH cycle %0d field %0d: rtl=%h sc=%h",
                     cycle, i, got[i], exp[i]);
        end
      end

      cycle = cycle + 1;
      if (cycle < num_cycles) begin
        @(negedge clock);
        apply_stim;
      end
    end

    $fclose(fd_stim);
    $fclose(fd_exp);
    $display("[rtl] compared %0d cycles, %0d mismatch(es)", cycle, mismatches);
    if (cycle == 0) begin
      $display("[rtl] COSIM FAIL: no stimulus consumed");
      $fatal(1);
    end
    if (mismatches == 0) begin
      $display("[rtl] RVX_CORE COSIM PASS");
    end else begin
      $display("[rtl] RVX_CORE COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #2000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
