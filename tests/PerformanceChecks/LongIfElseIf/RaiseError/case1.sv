module m;
  int x;
  always_comb begin
    if (1) x = 10;
    else if (2) x = 20;
    else if (3) x = 30;
    else if (4) x = 40;
    else if (5) x = 50;
  end
endmodule
