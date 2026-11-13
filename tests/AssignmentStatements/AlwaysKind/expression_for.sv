module expression_for(input bit clk);
  int q, r, s;
  always_ff @(posedge clk) begin
    for (int i = (q = 0); (q += 1) < 2; i = (r = 1)) begin
      s <= (q = 2);
    end
  end
endmodule
