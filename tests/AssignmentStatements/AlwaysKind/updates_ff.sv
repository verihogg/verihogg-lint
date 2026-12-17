module updates_ff(input bit clk);
  int q, r;
  always_ff @(posedge clk) begin
    q++; // expect-error at columns 5
    ++q; // expect-error at columns 5
    q--; // expect-error at columns 5
    --q; // expect-error at columns 5
    q <= r++; // expect-error at columns 10
    q <= --r; // expect-error at columns 10
  end
endmodule
