module tb;
  logic clk = 0, rst = 1;
  logic [63:0] enc_data_in, dec_data_out;
  logic [7:0] enc_control_in, dec_control_out;
  logic [65:0] enc_data_out, dec_data_in;
  logic dec_data_valid_in, dec_sync_error, dec_error_out;
  logic [65:0] encoder_snapshot;
  logic [73:0] decoder_snapshot;
  integer failures = 0;
  integer i;
  logic [63:0] random_word;

  top_64b66b_codec dut (
    .clk_in(clk), .rst_in(rst), .enc_data_in(enc_data_in),
    .enc_control_in(enc_control_in), .enc_data_out(enc_data_out),
    .dec_data_valid_in(dec_data_valid_in), .dec_data_in(dec_data_in),
    .dec_data_out(dec_data_out), .dec_control_out(dec_control_out),
    .dec_sync_error(dec_sync_error), .dec_error_out(dec_error_out));

  always #5 clk = ~clk;

  task automatic enc(input logic [63:0] d, input logic [7:0] c,
                     input logic [65:0] expected);
    begin
      @(negedge clk); enc_data_in = d; enc_control_in = c;
      @(posedge clk); #1;
      if (enc_data_out !== expected) begin
        $display("ENC mismatch d=%h c=%h got=%h expected=%h", d, c, enc_data_out, expected);
        failures = failures + 1;
      end
    end
  endtask

  task automatic dec(input logic [65:0] word, input logic [63:0] expected_data,
                     input logic [7:0] expected_control, input logic expected_sync,
                     input logic expected_error);
    begin
      @(negedge clk); dec_data_in = word; dec_data_valid_in = 1'b1;
      @(posedge clk); #1;
      if ((dec_sync_error !== expected_sync) || (dec_error_out !== expected_error) ||
          ((!expected_sync && !expected_error) &&
           ((dec_data_out !== expected_data) || (dec_control_out !== expected_control)))) begin
        $display("DEC mismatch word=%h got data=%h ctrl=%h sync=%b err=%b expected data=%h ctrl=%h sync=%b err=%b",
                 word, dec_data_out, dec_control_out, dec_sync_error, dec_error_out,
                 expected_data, expected_control, expected_sync, expected_error);
        failures = failures + 1;
      end
      @(negedge clk); dec_data_valid_in = 1'b0;
    end
  endtask

  initial begin
    enc_data_in = 0; enc_control_in = 0; dec_data_valid_in = 0; dec_data_in = 0;
    repeat (2) @(posedge clk); #1;
    if ((enc_data_out !== 0) || (dec_data_out !== 0) || (dec_sync_error !== 0)) failures = failures + 1;
    rst = 0;

    enc(64'hA5A5A5A5A5A5A5A5, 8'h00, 66'h1A5A5A5A5A5A5A5A5);
    for (i = 0; i < 16; i = i + 1) begin
      random_word = {$urandom, $urandom};
      enc(random_word, 8'h00, {2'b01, random_word});
    end
    enc(64'hFFFFFFFFFFFFFFFF, 8'h0F, 66'h20000000000000000);
    enc(64'h123456789ABCDEF0, 8'h81, 66'h20000000000000000);
    enc(64'h0707070707070707, 8'hFF, 66'h21E00000000000000);
    enc(64'hFEFEFEFEFEFEFEFE, 8'hFF, 66'h21E3C78F1E3C78F1E);
    enc(64'h07070707070707FD, 8'hFF, 66'h28700000000000000);
    enc(64'h070707070707FDAE, 8'hFE, 66'h299000000000000AE);
    enc(64'h0707070707FDA5A5, 8'hFC, 66'h2AA0000000000A5A5);
    enc(64'h07070707FDFEED55, 8'hF8, 66'h2B400000000FEED55);
    enc(64'h070707FD99887766, 8'hF0, 66'h2CC00000099887766);
    enc(64'h0707FDAABBCCDDEE, 8'hE0, 66'h2D20000AABBCCDDEE);
    enc(64'h07FDAAAAAA555555, 8'hC0, 66'h2E100AAAAAA555555);
    enc(64'hFD773388229911AA, 8'h80, 66'h2FF773388229911AA);
    enc(64'hDDCCBBFB07070707, 8'h1F, 66'h233DDCCBB00000000);
    enc(64'hAAAAAA9C07070707, 8'h1F, 66'h22DAAAAAAF0000000);
    enc(64'h3456789ABCDEF0FB, 8'h01, 66'h2783456789ABCDEF0);
    enc(64'h0707079C0707079C, 8'h11, 66'h255070707FF070707);
    enc(64'h777777FBDEEDDE9C, 8'h11, 66'h2667777770FDEEDDE);
    enc(64'h07070707ABCDEF9C, 8'hF1, 66'h24B0000000ABCDEFF);

    dec(66'h1A5A5A5A5A5A5A5A5, 64'hA5A5A5A5A5A5A5A5, 8'h00, 1'b0, 1'b0);
    for (i = 0; i < 16; i = i + 1) begin
      random_word = {$urandom, $urandom};
      dec({2'b01, random_word}, random_word, 8'h00, 1'b0, 1'b0);
    end
    dec(66'h00000000000000000, 64'h0, 8'h00, 1'b1, 1'b0);
    dec(66'h3DEADBEEF12345678, 64'h0, 8'h00, 1'b1, 1'b0);
    dec(66'h21E3C78F1E3C78F1E, 64'hFEFEFEFEFEFEFEFE, 8'hFF, 1'b0, 1'b0);
    dec(66'h233DDCCBB00000000, 64'hDDCCBBFB07070707, 8'h1F, 1'b0, 1'b0);
    dec(66'h2783456789ABCDEF0, 64'h3456789ABCDEF0FB, 8'h01, 1'b0, 1'b0);
    dec(66'h28700000000000000, 64'h07070707070707FD, 8'hFE, 1'b0, 1'b0);
    dec(66'h299000000000000AE, 64'h070707070707FDAE, 8'hFE, 1'b0, 1'b0);
    dec(66'h2AA0000000000A5A5, 64'h0707070707FDA5A5, 8'hFC, 1'b0, 1'b0);
    dec(66'h2B400000000FEED55, 64'h07070707FDFEED55, 8'hF8, 1'b0, 1'b0);
    dec(66'h2CC00000099887766, 64'h070707FD99887766, 8'hF0, 1'b0, 1'b0);
    dec(66'h2D200001234567890, 64'h0707FD1234567890, 8'hE0, 1'b0, 1'b0);
    dec(66'h2E100FFEEDDCCBBAA, 64'h07FDFFEEDDCCBBAA, 8'hC0, 1'b0, 1'b0);
    dec(66'h2FF773388229911AA, 64'hFD773388229911AA, 8'h80, 1'b0, 1'b0);
    dec(66'h22DAAAAAAF0000000, 64'hAAAAAA9C07070707, 8'h1F, 1'b0, 1'b0);
    dec(66'h255070707FF070707, 64'h0707079C0707079C, 8'h11, 1'b0, 1'b0);
    dec(66'h2667777770FDEEDDE, 64'h777777FBDEEDDE9C, 8'h11, 1'b0, 1'b0);
    dec(66'h21300000000000000, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h24B0000000ABCDEFF, 64'h07070707ABCDEF9C, 8'hF1, 1'b0, 1'b0);

    // Every control format with reserved bits must reject a malformed payload.
    dec(66'h21E00000000000001, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h233DDCCBB00000001, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h28700000000000001, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h299000000000001AE, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2AA0000000001A5A5, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2B400000001FEED55, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2CC00000199887766, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2D200011234567890, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2E101FFEEDDCCBBAA, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h22DAAAAAAE0000000, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h24B0000000ABCDEF0, 64'h07070707ABCDEF9C, 8'hF1, 1'b0, 1'b1);
    dec(66'h24B0000001ABCDEFF, 64'h07070707ABCDEF9C, 8'hF1, 1'b0, 1'b1);
    dec(66'h255070707FE070707, 64'h0, 8'h00, 1'b0, 1'b1);
    dec(66'h2667777770EDEEDDE, 64'h0, 8'h00, 1'b0, 1'b1);

    // Invalid-low holds decoder data, control, and both flags.
    dec(66'h24B0000000ABCDEFF, 64'h07070707ABCDEF9C, 8'hF1, 1'b0, 1'b0);
    @(negedge clk); dec_data_valid_in = 1'b0; dec_data_in = 0;
    decoder_snapshot = {dec_data_out, dec_control_out, dec_sync_error, dec_error_out};
    @(posedge clk); #1;
    if ({dec_data_out, dec_control_out, dec_sync_error, dec_error_out} !== decoder_snapshot)
      failures = failures + 1;

    // Active-high reset is synchronous, then clears every visible output.
    @(negedge clk); encoder_snapshot = enc_data_out;
    decoder_snapshot = {dec_data_out, dec_control_out, dec_sync_error, dec_error_out};
    rst = 1'b1; #2;
    if ((enc_data_out !== encoder_snapshot) ||
        ({dec_data_out, dec_control_out, dec_sync_error, dec_error_out} !== decoder_snapshot)) begin
      $display("reset cleared outputs asynchronously"); failures = failures + 1;
    end
    @(posedge clk); #1;
    if ({enc_data_out, dec_data_out, dec_control_out, dec_sync_error, dec_error_out} !== '0) begin
      $display("synchronous reset did not clear all outputs"); failures = failures + 1;
    end

    if (failures != 0) $fatal(1, "%0d functional mismatches", failures);
    $display("64b66b_codec_0001 functional PASS");
    $finish;
  end
endmodule
