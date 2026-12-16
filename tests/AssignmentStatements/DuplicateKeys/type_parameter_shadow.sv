package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class ClassType;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module local_type_parameter;
  localparam type p = ClassType;
  int a[p::T];
  initial a = '{1: 10, 5: 20};
endmodule

module port_type_parameter #(N = 1, type p = ClassType);
  localparam int K = p::K;
  int a[4];
  initial begin
    a = '{p::K: 10, p::K: 20, default: 0}; // expect-error
    a = '{K: 10, 1: 20, default: 0};
  end
endmodule
