module m;
  event a;
  event b;
  initial begin
    wait_order(a, b);
  end
endmodule
