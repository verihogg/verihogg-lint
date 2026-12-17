class external_method;
  integer value;
  extern function void update();
endclass

function void external_method::update();
  value <= 1; // expect-error
endfunction
