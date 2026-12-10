module m;
  event a;
  event b;
  initial begin
    @a;
    @b;
  end
endmodule
