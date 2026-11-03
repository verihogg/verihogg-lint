module comb_bad(input int d);
  int q;
  always_comb begin
    q <= d; // error
  end
endmodule
