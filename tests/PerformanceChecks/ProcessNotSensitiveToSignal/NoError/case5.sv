module m;
  logic clk, a, q;
  always @(posedge clk or a) q <= a;
endmodule
