module cv32e40p_lsu_monitor (
  input logic clk, input logic rst_n,
  input logic data_req_ex_i, input logic data_we_ex_i,
  input logic data_misaligned_ex_i, input logic [5:0] data_atop_ex_i,
  input logic data_gnt_i,
  output logic [15:0] store_count, output logic [15:0] load_count,
  output logic [15:0] misaligned_count, output logic [15:0] atomic_count,
  output logic [15:0] stall_count
);
  always_ff @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
      store_count <= 16'd0; load_count <= 16'd0;
      misaligned_count <= 16'd0; atomic_count <= 16'd0; stall_count <= 16'd0;
    end else if (data_req_ex_i) begin
      if (data_we_ex_i) store_count <= store_count + 16'd1;
      else load_count <= load_count + 16'd1;
      if (data_misaligned_ex_i) misaligned_count <= misaligned_count + 16'd1;
      if (|data_atop_ex_i) atomic_count <= atomic_count + 16'd1;
      if (!data_gnt_i) stall_count <= stall_count + 16'd1;
    end
  end
endmodule
