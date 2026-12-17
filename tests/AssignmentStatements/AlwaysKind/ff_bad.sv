module ff_bad(input bit clk, input int d);
  int q;
  always_ff @(posedge clk) begin
    q = d; // expect-error at columns 5
  end
endmodule
