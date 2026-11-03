module outside(input bit clk, input int d, output wire w);
  int q, y;
  assign w = (d <= 2);
  initial q = 0;
  always @(posedge clk) q = d;
  always_latch if (d) y <= d;
  task update(); q = d; endtask
  function int value(); return d; endfunction
  always_comb y = value();
endmodule
