module cbb_cdc_pulse #(
    parameter SYNC_STAGE = 2
)(
     input wire src_clk
   , input wire src_rstn
   , input wire dst_clk
   , input wire dst_rstn
   , input wire src_pulse
   ,output wire dst_pulse
);

//signal define
reg  toggle        ;
wire toggle_sync   ;
reg  toggle_sync_d1;

//main code
//pulse -> level
always @(posedge src_clk or negedge src_rstn)begin
    if(!src_rstn)
        toggle <= 1'b0;
    else if(src_pulse)
        toggle <= ~toggle;
end

//toggle sync
cbb_cdc_dsync    #(
    .SYNC_STAGE  (SYNC_STAGE )
   ,.DATA_W      (1          )
   ,.RST_VAL     (1'b0       )
) u_dsync        (
    .clk         (dst_clk    )
   ,.rst_n       (dst_rstn   )
   ,.sync_in     (toggle     )
   ,.sync_out    (toggle_sync)
);

//capture edge
always @(posedge dst_clk or negedge dst_rstn)begin
    if(!dst_rstn)
        toggle_sync_d1 <= 1'b0;
    else
        toggle_sync_d1 <= toggle_sync;
end

assign dst_pulse = toggle_sync ^ toggle_sync_d1;

endmodule