module m;
  event a;
  event b;
  initial begin
    wait_order(a, b) else $error("order violated");
  end
endmodule
