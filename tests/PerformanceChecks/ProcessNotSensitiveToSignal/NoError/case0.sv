module m;
  logic a, b, q;
  always @(a or b) q = a & b;
endmodule
