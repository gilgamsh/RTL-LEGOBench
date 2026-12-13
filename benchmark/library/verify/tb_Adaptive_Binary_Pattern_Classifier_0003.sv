`timescale 1ns/1ps

module tb_Min_Hamming_Distance_Finder;
    localparam integer BIT_WIDTH = 8;
    localparam integer REFERENCE_COUNT = 4;
    localparam integer LABEL_WIDTH = 4;

    logic [BIT_WIDTH-1:0] input_query;
    logic [REFERENCE_COUNT*BIT_WIDTH-1:0] reference_data;
    logic [REFERENCE_COUNT*LABEL_WIDTH-1:0] reference_labels;
    wire [LABEL_WIDTH-1:0] predicted_label;
    wire [$clog2(BIT_WIDTH+1)-1:0] min_distance;
    wire [$clog2(REFERENCE_COUNT)-1:0] match_index;
    wire [BIT_WIDTH-1:0] bitwise_features;
    wire is_input_uniform;

    Adaptive_Binary_Pattern_Classifier #(
        .BIT_WIDTH(BIT_WIDTH),
        .REFERENCE_COUNT(REFERENCE_COUNT),
        .LABEL_WIDTH(LABEL_WIDTH)
    ) uut (
        .input_query(input_query),
        .reference_data(reference_data),
        .reference_labels(reference_labels),
        .predicted_label(predicted_label),
        .min_distance(min_distance),
        .match_index(match_index),
        .bitwise_features(bitwise_features),
        .is_input_uniform(is_input_uniform)
    );

    task automatic apply_case(
        input logic [BIT_WIDTH-1:0] query,
        input logic [REFERENCE_COUNT*BIT_WIDTH-1:0] refs,
        input logic [REFERENCE_COUNT*LABEL_WIDTH-1:0] labels
    );
        begin
            input_query = query;
            reference_data = refs;
            reference_labels = labels;
            #1;
            $display("query=%h refs=%h labels=%h label=%h index=%0d distance=%0d features=%h uniform=%b",
                     input_query, reference_data, reference_labels,
                     predicted_label, match_index, min_distance,
                     bitwise_features, is_input_uniform);
        end
    endtask

    initial begin
        apply_case(8'hff, {4{8'hff}}, 16'h3210);
        apply_case(8'hcc, {8'h00, 8'hcc, 8'haa, 8'hf0}, 16'h3210);
        apply_case(8'h00, {8'h08, 8'h04, 8'h02, 8'h01}, 16'h3210);
        repeat (50)
            apply_case($urandom, {$urandom, $urandom}, $urandom);
        $finish;
    end
endmodule
