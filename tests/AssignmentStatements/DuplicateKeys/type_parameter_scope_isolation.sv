package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

interface interface_type_port #(parameter type p = C);
endinterface

program program_type_port #(parameter type p = C);
endprogram

function automatic int unit_function();
  localparam type p = C;
  return 0;
endfunction

config type_config;
  localparam type p = C;
  design package_scope_control;
endconfig

module package_scope_control;
  program nested_program #(type p = C);
  endprogram
  interface class NestedExplicitInterface #(parameter type p = C);
  endclass
  checker nested_checker();
    typedef C p;
  endchecker
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    a = '{1: 10, 2: 20};
    b = '{p::K: 10, 1: 20, default: 0}; // expect-error at columns 21
    b = '{p::K: 10, 2: 20, default: 0};
  end
endmodule
