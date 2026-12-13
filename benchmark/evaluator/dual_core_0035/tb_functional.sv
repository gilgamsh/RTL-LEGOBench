module tb;
  logic clk_48=0,rst_n=0,rx_j=1,rx_se0=0;
  logic tx_en,tx_j,tx_se0,data_in_valid=0;
  logic [7:0] data_in=0;
  logic [1:0] handshake=2'b01;
  logic [6:0] usb_address=7'd5;
  logic [3:0] endpoint;
  logic direction_in,setup,data_toggle=0;
  logic [7:0] data_out;
  logic usb_rst,transaction_active,data_strobe,success;
  integer failures=0,i;

  usb dut(.*);
  always #10 clk_48=~clk_48;

  task automatic require_binary;
    begin
      if ($isunknown({tx_en,tx_j,tx_se0,usb_rst,transaction_active,
                      endpoint,direction_in,setup,data_out,data_strobe,success})) begin
        $display("unknown USB output");
        failures=failures+1;
      end
    end
  endtask

  initial begin
    repeat(4) @(posedge clk_48);
    #3 rst_n=1;
    repeat(10) @(posedge clk_48);#1;
    require_binary();
    if(tx_en!==0 || tx_j!==1 || tx_se0!==0 || usb_rst!==0 ||
       transaction_active!==0 || endpoint!==0 || direction_in!==0 ||
       setup!==0 || data_out!==0 || data_strobe!==0 || success!==0)
      failures=failures+1;

    // USB full-speed reset is recognized after at least 2.5 us of SE0.
    @(negedge clk_48);rx_j=0;rx_se0=1;
    repeat(100) @(posedge clk_48);#1;
    if(usb_rst!==0) begin
      $display("USB reset asserted too early");
      failures=failures+1;
    end
    repeat(30) @(posedge clk_48);#1;
    if(usb_rst!==1) begin
      $display("sustained SE0 did not assert USB reset");
      failures=failures+1;
    end

    // Asynchronous active-low reset immediately returns all public outputs safe.
    #3 rst_n=0;#1;
    require_binary();
    if(usb_rst!==0 || tx_en!==0 || transaction_active!==0 || endpoint!==0 ||
       direction_in!==0 || setup!==0 || data_out!==0 ||
       data_strobe!==0 || success!==0)
      failures=failures+1;
    rx_j=1;rx_se0=0;
    repeat(3) @(posedge clk_48);rst_n=1;
    repeat(10) @(posedge clk_48);#1;
    if(usb_rst!==0) failures=failures+1;

    // Exercise the byte/control inputs and noisy line activity; outputs stay binary.
    for(i=0;i<128;i=i+1) begin
      @(negedge clk_48);
      rx_j=i[0]^i[2];
      rx_se0=0;
      data_in=i;
      data_in_valid=(i%3)==0;
      handshake=i[1:0];
      data_toggle=i[0];
      @(posedge clk_48);#1;
      require_binary();
    end
    data_in_valid=0;rx_j=1;handshake=2'b01;

    if(failures) $fatal(1,"%0d dual_core_0035 failures",failures);
    $display("dual_core_0035 functional PASS");
    $finish;
  end
endmodule
