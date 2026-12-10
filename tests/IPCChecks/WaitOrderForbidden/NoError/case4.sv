module m;
  logic a, b;
  initial begin
    wait(a);
    wait(b);
    wait(a && b);
  end
endmodule
