module expression_updates(input bit clk, input int d);
  int q, r, s;
  always_ff @(posedge clk) begin
    r <= (q = (s = d)); // expect-error at columns 11, 16: both nested blocking assignments
    r <= (q += d); // expect-error at columns 11: compound assignment
    r <= (q >>>= d); // expect-error at columns 11: compound shift
    if ((q = d) != 0) r <= d; // expect-error at columns 10: assignment in a condition
  end
endmodule
