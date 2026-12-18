module m;
  logic [3:0] a, b;
  logic [7:0] c, d;
  initial {c, d} = {a, b, a, b};
endmodule
