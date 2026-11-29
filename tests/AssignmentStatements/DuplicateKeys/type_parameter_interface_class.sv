package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module interface_class_qualifier;
  interface class p;
    typedef bit [3:0] T;
    localparam int K = 3;
  endclass
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule
