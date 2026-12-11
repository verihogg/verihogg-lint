module updates_ff(input bit clk, input bit enabled);
  int q, r;
  int a[2];
  always_ff @(posedge clk) begin
    q++; // expect-error at columns 5
    ++q; // expect-error at columns 5
    q--; // expect-error at columns 5
    --q; // expect-error at columns 5
    if (enabled) begin
      a[0]++; // expect-error at columns 7
      --a[1]; // expect-error at columns 7
    end
    q <= r++; // expect-error at columns 10
    q <= ++r; // expect-error at columns 10
    q <= r--; // expect-error at columns 10
    q <= --r; // expect-error at columns 10
  end
endmodule
