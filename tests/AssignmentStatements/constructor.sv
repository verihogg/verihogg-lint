class constructor_test;
  integer value;
  function new();
    value <= 1; // expect-error
  endfunction
endclass
