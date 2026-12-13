module cbb_cdc_dsync #(
    parameter SYNC_STAGE = 2 // f>800Mhz:2; f<=800Mhz:3 
    ,         DATA_W     = 8
    ,         RST_VAL    = 8'b0
)(
     input wire              clk      //dst_clk
   , input wire              rst_n
   , input wire [DATA_W-1:0] sync_in  //from dffr
   ,output wire [DATA_W-1:0] sync_out
);

//signal define
genvar i;
reg [DATA_W-1:0] sync_ff [SYNC_STAGE-1:0];

//main code
//sync stage:0
always @(posedge clk or negedge rst_n)begin
    if(!rst_n)
        sync_ff[0] <= RST_VAL;
    else
        sync_ff[0] <= sync_in;
end
//sync stage:1->n
generate
    for(i=1;i<SYNC_STAGE;i=i+1)begin:G_DSYNC
        always @(posedge clk or negedge rst_n)begin
            if(!rst_n)
                sync_ff[i] <= RST_VAL;
            else
                sync_ff[i] <= sync_ff[i-1];
        end
    end //END_G_SYNC
endgenerate

assign sync_out = sync_ff[SYNC_STAGE-1];

endmodule