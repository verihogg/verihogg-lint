module updates_for(input bit clk);
  int q, r, s, i;
  always_ff @(posedge clk) begin
    for (i = 0; i++ < 2; ++i) begin
      q++; // expect-error at columns 7: only the loop header is exempt
      q += i; // expect-error at columns 7
    end
    for (int j = (q = 0); (q += 1) < 2; j = (r = 1)) begin
      s <= (q = 2); // expect-error at columns 13: the nested assignment in the body is checked
    end
  end
endmodule
