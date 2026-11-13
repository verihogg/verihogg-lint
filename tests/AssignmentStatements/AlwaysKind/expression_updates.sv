module expression_updates(input bit clk, input int d);
  int q, r, s;
  logic [7:0] a;
  int values[2];
  always_ff @(posedge clk) begin
    r <= (q = d);
    r <= (q += d);
    r <= (q -= d);
    r <= (q *= d);
    r <= (q /= d);
    r <= (q %= d);
    r <= (q &= d);
    r <= (q |= d);
    r <= (q ^= d);
    r <= (q <<= d);
    r <= (q >>= d);
    r <= (q <<<= d);
    r <= (q >>>= d);
    r <= (q = (s = d));
    q = (r = d);
    r <= (a[3:0] = d);
    r <= (values[0] = d);
    if ((q = d) != 0) r <= d;
  end
endmodule
