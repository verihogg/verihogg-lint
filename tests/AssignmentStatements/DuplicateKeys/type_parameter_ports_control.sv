package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module unrelated_type #(type Other = C);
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

module default_type_name #(type Other = C, Alias = p::T);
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

module value_name #(int p = 7, type Other = C);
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

module value_parameter #(parameter int p = 7);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    b = '{p::K: 10, 1: 20, default: 0}; // expect-error at columns 21
  end
endmodule
