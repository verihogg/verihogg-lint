module compound(input bit clk);
  int q;
  always_ff @(posedge clk) begin
    q += 1; // expect-error at columns 5
  end
endmodule
