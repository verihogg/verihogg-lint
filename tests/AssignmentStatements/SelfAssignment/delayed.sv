module delayed;
  int a;
  initial begin
    a = #1 a;
    a <= #1 a;
  end
endmodule
