module m;
  logic [3:0] a, b;
  logic [7:0] c;
  initial c = {a + b};
endmodule
