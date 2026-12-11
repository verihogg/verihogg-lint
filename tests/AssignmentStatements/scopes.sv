integer global_value;
function void global_update();
  begin
    global_value <= 1; // expect-error
  end
endfunction

package values;
  integer package_value;
  function void update();
    package_value <= 1; // expect-error
  endfunction
endpackage

module scope_test;
  integer module_value;
  function void update();
    module_value <= 1; // expect-error
  endfunction
endmodule
