module clean(input bit clk, input int d);
  int q, y;
  always_ff @(posedge clk) q <= d;
  always_comb begin
    y = (d <= 3);
  end
endmodule
