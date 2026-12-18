module m;
  function automatic int f(int a);
    if (a == 1) return 10;
    else if (a == 2) return 25;
    else if (a == 3) return 50;
    else if (a == 4) return 60;
    else return 100;
  endfunction
endmodule
