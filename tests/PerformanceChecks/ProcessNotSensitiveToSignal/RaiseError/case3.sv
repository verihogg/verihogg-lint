module m;
  logic clk, a, d, q;
  always @(posedge clk or a) q <= d;
endmodule
