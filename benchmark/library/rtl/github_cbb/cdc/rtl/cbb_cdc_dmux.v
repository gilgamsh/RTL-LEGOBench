module cbb_cdc_dmux #(
    parameter SYNC_STAGE = 2
    ,         DATA_W     = 8
    ,         RST_VAL    = 8'b0
)(
     input wire              src_clk  //src_clk
   , input wire              src_rstn
   , input wire              dst_clk  //dst_clk
   , input wire              dst_rstn
   , input wire              src_vld  //from dff, level
   , input wire [DATA_W-1:0] src_data //from dff
   ,output reg               dst_vld  //from dff, pulse
   ,output reg  [DATA_W-1:0] dst_data
);

//signal define
reg  src_vld_r     ;
wire src_vld_sync  ;
reg  src_vld_sync_r;
wire dst_pulse     ;

//main code
always @(posedge src_clk or negedge src_rstn)begin
    if(!src_rstn)
        src_vld_r <= 1'b0;
    else
        src_vld_r <= src_vld;
end

//data vld sync
cbb_cdc_dsync    #(
    .SYNC_STAGE  (SYNC_STAGE  )
   ,.DATA_W      (1           )
   ,.RST_VAL     (1'b0        )
) u_dsync        (
    .clk         (dst_clk     )
   ,.rst_n       (dst_rstn    )
   ,.sync_in     (src_vld_r   )
   ,.sync_out    (src_vld_sync)
);

//collect data 
always @(posedge dst_clk or negedge dst_rstn)begin
    if(!dst_rstn)
        dst_data <= RST_VAL; 
    else if(src_vld_sync)
        dst_data <= src_data;
end

//output data vld
always @(posedge dst_clk or negedge dst_rstn)begin
    if(!dst_rstn)
        src_vld_sync_r <= 1'b0;
    else
        src_vld_sync_r <= src_vld_sync;
end

assign dst_pulse = src_vld_sync & ~src_vld_sync_r;

always @(posedge dst_clk or negedge dst_rstn)begin
    if(!dst_rstn)
        dst_vld <= 1'b0;
    else
        dst_vld <= dst_pulse;
end

endmodule