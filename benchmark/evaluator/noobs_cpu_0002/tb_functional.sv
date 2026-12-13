`timescale 1ns/1ps
module tb;
  reg clk = 0, reset_ = 0;
  reg [7:0] i_data, m_rd_data = 0;
  wire [11:0] i_addr, m_addr;
  wire [7:0] m_wr_data;
  wire m_rd, m_wr, m_en;
  reg [7:0] imem [0:4095];
  reg [7:0] dmem [0:4095];
  integer index, timeout;
  reg [11:0] halted_pc;

  noobs_cpu dut (
    .clk(clk), .reset_(reset_), .i_data(i_data), .i_addr(i_addr),
    .m_rd_data(m_rd_data), .m_wr_data(m_wr_data), .m_addr(m_addr),
    .m_rd(m_rd), .m_wr(m_wr), .m_en(m_en)
  );
  always #5 clk = ~clk;
  always @(*) i_data = imem[i_addr];
  always @(*) m_rd_data = dmem[m_addr];
  always @(posedge clk) begin
    if (m_en && m_rd && m_wr) $fatal(1, "simultaneous memory read/write");
    if (m_en && m_wr) dmem[m_addr] <= m_wr_data;
  end

  initial begin
    for (index = 0; index < 4096; index++) begin
      imem[index] = 0;
      dmem[index] = 0;
    end
    // LOAD R0,[8]; LOAD R1,[9]; ADD R0,R1; STORE R0,[10]; HALT.
    imem[0] = 8'hc0; imem[1] = 8'h08;
    imem[2] = 8'hc8; imem[3] = 8'h09;
    imem[4] = 8'h21;
    imem[5] = 8'he0; imem[6] = 8'h0a;
    imem[7] = 8'h02;
    dmem[8] = 8'h0f;
    dmem[9] = 8'h12;

    repeat (3) @(posedge clk);
    if (dut.u_reg_file.reg0 !== 0 || dut.u_reg_file.reg1 !== 0 ||
        dut.u_reg_file.reg2 !== 0 || dut.u_reg_file.reg3 !== 0 ||
        dut.u_execute.sr !== 0 || dut.u_ifetch.PC !== 0 ||
        dut.u_idecode.halted !== 0)
      $fatal(1, "synchronous reset state mismatch");
    reset_ = 1;

    timeout = 0;
    while (!dut.u_idecode.halted && timeout < 100) begin
      @(posedge clk);
      timeout++;
    end
    if (!dut.u_idecode.halted) $fatal(1, "HALT timeout");
    repeat (2) @(posedge clk);
    if (dut.u_reg_file.reg0 !== 8'h21 || dut.u_reg_file.reg1 !== 8'h12 ||
        dut.u_reg_file.reg2 !== 0 || dut.u_reg_file.reg3 !== 0)
      $fatal(1, "ALU/register result mismatch %h %h",
             dut.u_reg_file.reg0, dut.u_reg_file.reg1);
    if (dmem[12'h00a] !== 8'h21)
      $fatal(1, "LOAD/STORE result mismatch %h", dmem[12'h00a]);

    halted_pc = dut.u_ifetch.PC;
    repeat (4) @(posedge clk);
    if (dut.u_ifetch.PC !== halted_pc || m_en)
      $fatal(1, "HALT did not quiesce pipeline");

    reset_ = 0;
    repeat (2) @(posedge clk);
    if (dut.u_reg_file.reg0 !== 0 || dut.u_reg_file.reg1 !== 0 ||
        dut.u_execute.sr !== 0 || dut.u_ifetch.PC !== 0 ||
        dut.u_idecode.halted !== 0)
      $fatal(1, "second synchronous reset failed");
    $display("noobs_cpu_0002 functional PASS");
    $finish;
  end
endmodule
