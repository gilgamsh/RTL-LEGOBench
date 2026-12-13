`timescale 1ns/1ps
module tb;
  parameter BIT_WIDTH=8;
  parameter REFERENCE_COUNT=8;
  parameter LABEL_WIDTH=4;
  localparam DIST_WIDTH=$clog2(BIT_WIDTH+1);
  localparam INDEX_WIDTH=(REFERENCE_COUNT<=1)?1:$clog2(REFERENCE_COUNT);
  reg [BIT_WIDTH-1:0] input_query,qtemp;
  reg [REFERENCE_COUNT*BIT_WIDTH-1:0] reference_data,refs;
  reg [REFERENCE_COUNT*LABEL_WIDTH-1:0] reference_labels,labels;
  wire [LABEL_WIDTH-1:0] predicted_label;
  wire [DIST_WIDTH-1:0] min_distance;
  wire [INDEX_WIDTH-1:0] match_index;
  wire [BIT_WIDTH-1:0] bitwise_features;
  wire is_input_uniform;
  integer i,j,k,distance,best_distance,best_index;
  reg [LABEL_WIDTH-1:0] expected_label;
  reg [BIT_WIDTH-1:0] expected_features;

  Adaptive_Binary_Pattern_Classifier #(
    .BIT_WIDTH(BIT_WIDTH),.REFERENCE_COUNT(REFERENCE_COUNT),
    .LABEL_WIDTH(LABEL_WIDTH)
  ) dut(.*);

  task automatic check_model(
      input [BIT_WIDTH-1:0] query,
      input [REFERENCE_COUNT*BIT_WIDTH-1:0] packed_refs,
      input [REFERENCE_COUNT*LABEL_WIDTH-1:0] packed_labels);
    begin
      input_query=query;reference_data=packed_refs;reference_labels=packed_labels;
      best_distance=BIT_WIDTH+1;best_index=0;
      for(j=0;j<REFERENCE_COUNT;j=j+1) begin
        distance=0;
        for(k=0;k<BIT_WIDTH;k=k+1)
          distance=distance+(query[k]^packed_refs[j*BIT_WIDTH+k]);
        if(distance<best_distance) begin
          best_distance=distance;best_index=j;
        end
      end
      expected_label=packed_labels[best_index*LABEL_WIDTH +: LABEL_WIDTH];
      expected_features=query^(query>>1);
      #1;
      if(predicted_label!==expected_label || min_distance!==best_distance ||
         match_index!==best_index || bitwise_features!==expected_features ||
         is_input_uniform!==(&query))
        $fatal(1,"classifier mismatch BW=%0d RC=%0d LW=%0d q=%h label=%h/%h d=%0d/%0d i=%0d/%0d feat=%h/%h uniform=%b/%b",
          BIT_WIDTH,REFERENCE_COUNT,LABEL_WIDTH,query,
          predicted_label,expected_label,min_distance,best_distance,
          match_index,best_index,bitwise_features,expected_features,
          is_input_uniform,&query);
    end
  endtask

  initial begin
    refs='0;labels='0;qtemp={BIT_WIDTH{1'b1}};
    refs[0 +: BIT_WIDTH]=qtemp;labels[0 +: LABEL_WIDTH]='hA;
    check_model(qtemp,refs,labels);

    refs='0;labels='0;qtemp={BIT_WIDTH{1'b1}}>>1;
    refs[(REFERENCE_COUNT-1)*BIT_WIDTH +: BIT_WIDTH]=qtemp;
    labels[(REFERENCE_COUNT-1)*LABEL_WIDTH +: LABEL_WIDTH]='hD;
    check_model(qtemp,refs,labels);

    if(REFERENCE_COUNT>1) begin
      refs={REFERENCE_COUNT{{BIT_WIDTH{1'b1}}}};labels='0;
      refs[0 +: BIT_WIDTH]='0;refs[0]=1'b1;
      refs[BIT_WIDTH +: BIT_WIDTH]='0;
      refs[BIT_WIDTH+((BIT_WIDTH>1)?1:0)]=1'b1;
      labels[0 +: LABEL_WIDTH]='h5;labels[LABEL_WIDTH +: LABEL_WIDTH]='h6;
      check_model('0,refs,labels);
    end

    refs={REFERENCE_COUNT{{BIT_WIDTH{1'b1}}}};labels='0;
    labels[0 +: LABEL_WIDTH]='h7;
    check_model({BIT_WIDTH{1'b1}},refs,labels);

    refs='0;labels='0;check_model('0,refs,labels);

    for(i=0;i<50;i=i+1) begin
      refs='0;labels='0;
      for(j=0;j<REFERENCE_COUNT;j=j+1) begin
        refs[j*BIT_WIDTH +: BIT_WIDTH]=$urandom;
        labels[j*LABEL_WIDTH +: LABEL_WIDTH]=$urandom;
      end
      check_model($urandom,refs,labels);
    end
    $display("Min_Hamming_Distance_Finder_0003 functional PASS");
    $finish;
  end
endmodule
