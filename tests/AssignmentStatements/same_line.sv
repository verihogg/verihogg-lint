class same_line;
  integer value;
  function void update();
    value <= 1; value <= 2; // expect-error at columns 5, 17
    value <= (value <= 2); // expect-error: only the outer operator is an assignment
  endfunction
endclass
