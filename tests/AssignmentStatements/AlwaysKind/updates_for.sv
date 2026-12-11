module updates_for(input bit clk);
  int q, r, i;
  always_ff @(posedge clk) begin
    for (i = 0; i++ < 2; ++i) begin
      q++; // expect-error at columns 7: update in the loop body
      for (int j = 0; j < 2; j = j + 1)
        --r; // expect-error at columns 9: update in the nested loop body
    end
    for (int k = (q = 0); k < 2; k += 1)
      q <= k;
    for (int n = 0; n < 2; n++)
      q += n; // expect-error at columns 7: compound assignment in the loop body
  end
endmodule
