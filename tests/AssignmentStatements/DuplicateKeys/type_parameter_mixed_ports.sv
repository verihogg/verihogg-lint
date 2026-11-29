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
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module typed_value_first #(int N = 1, type p = C);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module explicit_value_first #(parameter int N = 1, type Other = C, p = Other);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module local_value_first #(localparam int N = 1, type p = C);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module value_after_type #(type p = C, int N = 1);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module short_after_explicit #(parameter type Other = C, type p = Other);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module explicit_after_short #(type Other = C, parameter type p = Other);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module alternating_types #(type A = int, A N = 1, type p = C, type B = int);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

module local_type_list #(localparam type Other = C, p = Other);
  typedef p::T U;
  localparam p::T I = 4'd15;
  localparam int J = p::K;
  int a[U];
  int b[16];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
    b = '{J: 10, 1: 20, default: 0};
    b = '{I: 10, 3: 20, default: 0};
    b = '{p::K + 1: 10, 2: 20, default: 0};
  end
endmodule

package q;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

module multiple_shadowed_qualifiers #(type p = C, q = p);
  typedef p::T U;
  typedef q::T V;
  int a[U];
  int b[V];
  int c[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{1: 10, 5: 20};
    c = '{p::K: 10, 1: 20, default: 0};
    c = '{q::K: 10, 1: 20, default: 0};
  end
endmodule
