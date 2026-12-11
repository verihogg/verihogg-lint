package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

package helper;
  typedef int D;
endpackage

module nested_type_port #(type p = C);
  int a[16];
  initial begin : outer_block
    localparam int J = p::K;
    begin
      localparam p::T I = 4'd15;
      a = '{p::K: 10, 1: 20, default: 0};
      a = '{J: 10, 1: 20, default: 0};
      a = '{I: 10, 3: 20, default: 0};
      a = '{p::K: 10, p::K: 20, default: 0}; // expect-error at columns 23
    end
  end
endmodule

module nested_class_port;
  class Inner #(type p = C);
  endclass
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

module unrelated_import #(type Other = C);
  import helper::D;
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

module shadowed_with_import #(type p = C);
  import helper::D;
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule
