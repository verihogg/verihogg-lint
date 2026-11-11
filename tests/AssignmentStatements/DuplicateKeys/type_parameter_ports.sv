package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module short_type #(type p = C);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module short_list_first #(type p = C, Other = int);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module short_list_last #(type Other = int, p = C);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module short_no_default #(type p);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module short_list_no_default #(type Other, p);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module explicit_no_default #(parameter type p);
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20};
    b = '{p::K: 10, 1: 20, default: 0};
  end
endmodule

module required_type_arguments;
  short_no_default #(.p(C)) single_type();
  short_list_no_default #(.Other(int), .p(C)) type_list();
  explicit_no_default #(.p(C)) explicit_type();
endmodule
