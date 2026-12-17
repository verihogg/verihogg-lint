module outside(input bit clk, input int d, output wire w);
  int q, latch_value, comb_value;
  assign w = (d <= 2);
  initial q = 0;
  always @(posedge clk) q = d;
  always_latch if (d) latch_value <= d;
  task update(); q = d; endtask
  function int value(); return d; endfunction
  always_comb comb_value = value();
endmodule
