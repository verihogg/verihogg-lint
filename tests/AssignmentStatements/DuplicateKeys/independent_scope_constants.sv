package scope_values;
  localparam int I = 2;
  typedef int T;
endpackage
package other_values;
  localparam int I = 3;
endpackage
module independent_scope_values;
  localparam int I = 1;
  typedef enum {A, B} E;
  import scope_values::T;
  int a[4];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
  end
  initial begin : enum_shadow
    typedef enum {I = 2, J = 3} Local;
    localparam int K = 1;
    a = '{I: 10, 1: 20, default: 0};
    a = '{K: 10, 1: 20, default: 0}; // expect-error at columns 18
  end
endmodule

module unused_ambiguous_imports;
  import scope_values::*;
  import other_values::*;
  localparam int K = 1;
  localparam [3:0] W = 4;
  typedef bit [W-1:0] Index;
  int a[Index];
  initial begin
    a = '{K: 10, 1: 20}; // expect-error at columns 18
    a = '{K: 10, 2: 20};
  end
endmodule
module imported_constant_dependencies;
  import scope_values::I;
  localparam int K = I - 1;
  int a[4];
  initial begin
    a = '{K: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{K: 10, 2: 20, default: 0};
    begin
      localparam int I = 3;
      a = '{I: 10, 3: 20, default: 0}; // expect-error at columns 20
      a = '{I: 10, 2: 20, default: 0};
    end
  end
endmodule
module wildcard_constant_dependencies;
  import scope_values::*;
  localparam int K = I - 1;
  int a[4];
  initial begin
    a = '{K: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{K: 10, 2: 20, default: 0};
  end
endmodule

module generated_enum_shadow;
  localparam int I0 = 1;
  int a[4];
  initial begin
    typedef enum {E[2] = 2} Unrelated;
    a = '{I0: 10, 1: 20, default: 0}; // expect-error at columns 19
  end
  initial begin
    typedef enum {I[2] = 2} Shadowed;
    localparam int K = 1;
    a = '{I0: 10, 1: 20, default: 0};
    a = '{K: 10, 1: 20, default: 0}; // expect-error at columns 18
  end
endmodule
