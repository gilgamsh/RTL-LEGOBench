module tb_cv32e40p_lsu_monitor;
  logic clk = 0, rst_n = 1;
  logic data_req_ex_i = 0, data_we_ex_i = 0;
  logic data_misaligned_ex_i = 0, data_gnt_i = 0;
  logic [5:0] data_atop_ex_i = 0;
  wire [15:0] store_count, load_count, misaligned_count;
  wire [15:0] atomic_count, stall_count;

  always #5 clk = ~clk;
  cv32e40p_lsu_monitor dut (.*);

  initial begin
    #1 rst_n = 0;
    #1;
    if ({store_count, load_count, misaligned_count, atomic_count, stall_count} !== 0)
      $fatal(1, "monitor asynchronous reset failed");
    @(negedge clk); rst_n = 1;

    // Idle cycles do not count even when grant is low.
    repeat (2) @(posedge clk);
    if ({store_count, load_count, misaligned_count, atomic_count, stall_count} !== 0)
      $fatal(1, "monitor counted idle cycles");

    @(negedge clk);
    data_req_ex_i = 1; data_we_ex_i = 1; data_gnt_i = 0;
    repeat (3) @(posedge clk);
    @(negedge clk);
    data_we_ex_i = 0; data_misaligned_ex_i = 1;
    data_atop_ex_i = 6'b100000; data_gnt_i = 1;
    @(posedge clk); #1;
    data_req_ex_i = 0; data_misaligned_ex_i = 0; data_atop_ex_i = 0;

    if (store_count !== 3 || load_count !== 1 || misaligned_count !== 1 ||
        atomic_count !== 1 || stall_count !== 3)
      $fatal(1, "monitor category mismatch");

    #2 rst_n = 0;
    #1;
    if ({store_count, load_count, misaligned_count, atomic_count, stall_count} !== 0)
      $fatal(1, "monitor midstream reset failed");
    $display("cv32e40p LSU monitor PASS");
    $finish;
  end
endmodule
