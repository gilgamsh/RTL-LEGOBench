module clk_div2 (
  input  wire clk_1x,
  input  wire rst_n,
  output wire clk_0p5x
);

  wire cdiv_inv;

  // =============================================================================
  // Tie off DFT signals
  // =============================================================================

  // =============================================================================
  // Instantiate the gates
  // =============================================================================
  wire cdiv_ff;
  wire clk_0p5x_pre;

  // Toggle flip-flop for divide-by-2
  COTSTD_SDFFKCN_WRAP CLK_DIV_FLOP_dt
  (
    .CK  (clk_1x),
    .D   (cdiv_inv),
    .RN  (rst_n),
    .Q   (cdiv_ff),
    .QN  ()
  );

  // Feedback inverter for toggle flip-flop
  COTSTD_INV_WRAP CLK_DIV_FB_INV_dt
  (
    .A (cdiv_ff),
    .Y (cdiv_inv)
  );

  // Output re-timing register
  COTSTD_SDFFKCN_WRAP U_CLK_DIV_REG_dt
  (
    .CK  (clk_1x),
    .D   (cdiv_ff),
    .RN  (rst_n),
    .Q   (clk_0p5x_pre),
    .QN  ()
  );

  assign #0.1 clk_0p5x = clk_0p5x_pre;

endmodule // clk_div2
