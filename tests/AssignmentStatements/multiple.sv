class multiple;
  integer a;
  integer b;
  function void update();
    a <= 1; // expect-error
    b <= 2; // expect-error
    a <= (a <= b); // expect-error
  endfunction
endclass
