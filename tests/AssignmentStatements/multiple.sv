class multiple;
  integer a;
  integer b;
  function void update();
    a <= 1;
    b <= 2;
    a <= (a <= b);
  endfunction
endclass
