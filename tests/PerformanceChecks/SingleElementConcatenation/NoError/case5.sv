module m;
  logic [3:0] a, b;
  logic [15:0] out;
  initial out = {4'b0, a, b, 4'hF};
endmodule
