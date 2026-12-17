module comb_bad(input int d);
  int q;
  always_comb begin
    q <= d; // expect-error at columns 5
  end
endmodule
