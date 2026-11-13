module updates_contexts(input bit clk);
  int a, b, c, d, e, f;
  always_comb begin
    a++; ++a; a--; --a;
  end
  always @(posedge clk) begin
    b++; ++b; b--; --b;
  end
  always_latch begin
    c++; ++c; c--; --c;
  end
  initial begin
    d++; ++d; d--; --d;
  end
  task update();
    e++; ++e; e--; --e;
  endtask
  function int value();
    f++; ++f; f--; --f;
    return f;
  endfunction
endmodule
