package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class ClassType;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module local_type_parameter;
  class C;
    typedef bit [3:0] T;
    localparam int K = 3;
  endclass
  localparam type p = C;
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module port_type_parameter #(parameter type p = ClassType);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module nested_type_parameter;
  initial begin : block_scope
    localparam type Other = ClassType, p = Other;
    int a[p::T];
    int b[4];
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule
