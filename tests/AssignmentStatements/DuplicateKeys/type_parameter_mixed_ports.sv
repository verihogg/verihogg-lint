package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module untyped_value_first #(N = 1, type p = C);
  typedef p::T U;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
  end
endmodule

module local_value_first #(localparam int N = 1, type p = C);
  typedef p::T U;
  int a[U];
  initial begin
    a = '{1: 10, 5: 20};
  end
endmodule

module alternating_types #(type A = int, A N = 1, type p = C, type B = int);
  int b[16];
  initial begin
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

package q;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

module multiple_shadowed_qualifiers #(type p = C, q = p);
  typedef q::T V;
  int b[V];
  initial begin
    b = '{1: 10, 5: 20};
  end
endmodule
