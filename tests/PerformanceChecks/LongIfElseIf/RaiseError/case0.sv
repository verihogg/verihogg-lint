module m;
  int x;
  always_comb begin
    if (1) x = 10;
    else if (2) x = 25;
    else if (3) x = 50;
    else if (4) x = 60;
    else x = 100;
  end
endmodule
