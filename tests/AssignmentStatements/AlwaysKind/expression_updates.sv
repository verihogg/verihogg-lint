module expression_updates(input bit clk, input int d);
  int q, r, s;
  logic [7:0] a;
  int values[2];
  always_ff @(posedge clk) begin
    r <= (q = d); // expect-error at columns 11: blocking assignment inside the non-blocking RHS
    r <= (q += d); // expect-error at columns 11: compound assignment inside the non-blocking RHS
    r <= (q -= d); // expect-error at columns 11
    r <= (q *= d); // expect-error at columns 11
    r <= (q /= d); // expect-error at columns 11
    r <= (q %= d); // expect-error at columns 11
    r <= (q &= d); // expect-error at columns 11
    r <= (q |= d); // expect-error at columns 11
    r <= (q ^= d); // expect-error at columns 11
    r <= (q <<= d); // expect-error at columns 11
    r <= (q >>= d); // expect-error at columns 11
    r <= (q <<<= d); // expect-error at columns 11
    r <= (q >>>= d); // expect-error at columns 11
    r <= (q = (s = d)); // expect-error at columns 11, 16: both nested blocking assignments
    q = (r = d); // expect-error at columns 5, 10: both the outer assignment and the assignment in its RHS
    r <= (a[3:0] = d); // expect-error at columns 11: blocking assignment to a slice inside the RHS
    r <= (values[0] = d); // expect-error at columns 11: blocking assignment to an array element inside the RHS
    if ((q = d) != 0) r <= d; // expect-error at columns 10: blocking assignment in the if condition
  end
endmodule
