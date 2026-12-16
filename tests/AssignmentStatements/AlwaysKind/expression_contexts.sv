module expression_contexts(input bit clk, input int d);
  int a, b, c, e, f, y, z;
  always_comb begin
    a = (b += d);
    b++;
    a = --b;
  end
  always @(posedge clk) c <= (e = d);
  always_latch c--;
  initial c = (e += d);
  task update(); f = (e = d); endtask
  function int value();
    return ++f;
  endfunction
  always_ff @(posedge clk) begin
    update();
    z <= value();
  end
  always_comb y <= (z = d); // expect-error at columns 15
endmodule
