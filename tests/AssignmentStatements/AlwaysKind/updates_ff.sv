module updates_ff(input bit clk, input bit enabled);
  int q, r;
  int a[2];
  always_ff @(posedge clk) begin
    q++;
    ++q;
    q--;
    --q;
    if (enabled) begin
      a[0]++;
      --a[1];
    end
    q <= r++;
    q <= ++r;
    q <= r--;
    q <= --r;
  end
endmodule
