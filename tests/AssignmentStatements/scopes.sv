integer global_value;
function void global_update();
  begin
    global_value <= 1;
  end
endfunction

package values;
  integer package_value;
  function void update();
    package_value <= 1;
  endfunction
endpackage

module scope_test;
  integer module_value;
  function void update();
    module_value <= 1;
  endfunction
endmodule
