// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] sdi;
reg [0:0] spi_en;
reg [7:0] spi_frm;
reg [0:0] spi_frm_fwe;
wire [0:0] csn;reg [0:0] e_csn;
wire [0:0] sck;reg [0:0] e_sck;
wire [0:0] sdo;reg [0:0] e_sdo;
wire [0:0] sdoe;reg [0:0] e_sdoe;
wire [7:0] spi_frm_bwd;reg [7:0] e_spi_frm_bwd;
wire [0:0] spi_frm_bwe;reg [0:0] e_spi_frm_bwe;
wire [0:0] spi_busy;reg [0:0] e_spi_busy;
spi_rw_reg #(.CMD_LEN(4),.DATA_LEN(4),.RW_POS(7),.CLK_DIV(4),.CPOL(1),.CPHA(1),.TURNROUND(0)) dut(.clk(clk),.rst_n(rst_n),.sdi(sdi),.spi_en(spi_en),.spi_frm(spi_frm),.spi_frm_fwe(spi_frm_fwe),.csn(csn),.sck(sck),.sdo(sdo),.sdoe(sdoe),.spi_frm_bwd(spi_frm_bwd),.spi_frm_bwe(spi_frm_bwe),.spi_busy(spi_busy));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h\n",rst_n,sdi,spi_en,spi_frm,spi_frm_fwe);if(r!=5)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h %h %h %h %h\n",e_csn,e_sck,e_sdo,e_sdoe,e_spi_frm_bwd,e_spi_frm_bwe,e_spi_busy);if(r!=7)$fatal(1);if(csn!==e_csn)$fatal(1,"spi_rw_reg cycle %0d csn %h != %h",i,csn,e_csn);if(sck!==e_sck)$fatal(1,"spi_rw_reg cycle %0d sck %h != %h",i,sck,e_sck);if(sdo!==e_sdo)$fatal(1,"spi_rw_reg cycle %0d sdo %h != %h",i,sdo,e_sdo);if(sdoe!==e_sdoe)$fatal(1,"spi_rw_reg cycle %0d sdoe %h != %h",i,sdoe,e_sdoe);if(spi_frm_bwd!==e_spi_frm_bwd)$fatal(1,"spi_rw_reg cycle %0d spi_frm_bwd %h != %h",i,spi_frm_bwd,e_spi_frm_bwd);if(spi_frm_bwe!==e_spi_frm_bwe)$fatal(1,"spi_rw_reg cycle %0d spi_frm_bwe %h != %h",i,spi_frm_bwe,e_spi_frm_bwe);if(spi_busy!==e_spi_busy)$fatal(1,"spi_rw_reg cycle %0d spi_busy %h != %h",i,spi_busy,e_spi_busy);end $display("COSIM PASS spi_rw_reg 512 cycles");$finish;end endmodule
