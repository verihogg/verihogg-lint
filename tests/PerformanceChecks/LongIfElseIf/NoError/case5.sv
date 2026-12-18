module m;
  int x;
  always_comb begin
    if (1) x = 1;
    else if (2) x = 2;
    else x = 3;

    if (4) x = 4;
    else if (5) x = 5;
    else x = 6;
  end
endmodule
