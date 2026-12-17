class my_class;
  integer a;
  integer b;
  function void foo();
    a <= a - 1; // expect-error at columns 5
    b = b + a;
  endfunction
endclass
