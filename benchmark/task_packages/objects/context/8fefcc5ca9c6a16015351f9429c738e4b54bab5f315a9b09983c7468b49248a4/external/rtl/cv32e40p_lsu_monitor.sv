module cv32e40p_lsu_monitor (
    input  logic        clk,
    input  logic        rst_n,

    input  logic        data_req_ex_i,
    input  logic        data_we_ex_i,
    input  logic        data_misaligned_ex_i,  // Should be set when misalignment occurs
    input  logic [5:0]  data_atop_ex_i,        // Should be set for atomic operations
    input  logic        data_gnt_i,

    output logic [15:0] store_count,
    output logic [15:0] load_count,
    output logic [15:0] misaligned_count,
    output logic [15:0] atomic_count,
    output logic [15:0] stall_count
);

  always_ff @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
      store_count      <= 0;
      load_count       <= 0;
      misaligned_count <= 0;
      atomic_count     <= 0;
      stall_count      <= 0;
    end else begin
      if (data_req_ex_i) begin
        if (data_we_ex_i) begin
          store_count <= store_count + 1;
        end else begin
          load_count  <= load_count + 1;
        end

        // Increment misaligned count if misalignment detected
        if (data_misaligned_ex_i) begin
          misaligned_count <= misaligned_count + 1;
        end

        // Increment atomic count if atomic operation is indicated
        if (|data_atop_ex_i) begin
          atomic_count <= atomic_count + 1;
        end

        // Increment stall count if request is not granted
        if (!data_gnt_i) begin
          stall_count <= stall_count + 1;
        end
      end
    end
  end

endmodule
