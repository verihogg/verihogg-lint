module expression_for(input bit clk);
  int q, r, s;
  always_ff @(posedge clk) begin
    for (int i = (q = 0); (q += 1) < 2; i = (r = 1)) begin
      s <= (q = 2); // expect-error at columns 13: the loop body is checked; updates in the for header are exempt
    end
  end
endmodule
