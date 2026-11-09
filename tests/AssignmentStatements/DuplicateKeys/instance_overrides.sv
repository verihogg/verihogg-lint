module leaf #(parameter int K = 1);
  localparam int INDEX = K;
  int values[2];
  initial values = '{INDEX: 10, 1: 20, default: 0};
endmodule
module top;
  leaf #(.K(0)) first();
  leaf #(.K(1)) second();
endmodule
