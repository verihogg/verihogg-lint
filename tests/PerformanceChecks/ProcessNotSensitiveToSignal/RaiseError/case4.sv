module m;
  logic a, b, q, r;
  always @(a or b) begin
    q = a;
    r = 1;
  end
endmodule
