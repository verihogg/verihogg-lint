module m;
  logic a, b, c, q;
  always @(a or b or c) q = a & b;
endmodule
