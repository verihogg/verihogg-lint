package explicit_types_p;
  typedef bit [1:0] Index;
  localparam type Alias = Index;
endpackage
package explicit_types_q;
  typedef bit [3:0] Index;
  localparam type Alias = Index;
endpackage
module explicit_type_first;
  import explicit_types_p::Index;
  import explicit_types_q::*;
  localparam Index K = 5;
  int a[Index];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    a = '{1: 10, 2: 20};
    a = '{K: 10, 1: 20}; // expect-error at columns 18
    a = '{K: 10, 2: 20};
    begin : inner
      typedef bit [3:0] Index;
      int b[Index];
      b = '{1: 10, 5: 20};
      b = '{1: 10, 17: 20}; // expect-error at columns 20
    end
  end
endmodule
module explicit_type_last;
  import explicit_types_q::*;
  import explicit_types_p::Alias;
  int a[Alias];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    a = '{1: 10, 2: 20};
  end
endmodule
module explicit_wider_type;
  import explicit_types_p::*;
  import explicit_types_q::Index;
  int a[Index];
  initial begin
    a = '{1: 10, 5: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
  end
endmodule
package explicit_dimensions_p;
  localparam int Size = 4;
  localparam type Index = bit [3:0];
endpackage
package explicit_dimensions_q;
  typedef bit [1:0] Size;
  localparam int Index = 4;
endpackage
module explicit_value_dimension;
  import explicit_dimensions_p::Size;
  import explicit_dimensions_q::*;
  int a[Size];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20, default: 0}; // expect-error at columns 28
    a = '{1'd1 + 1'd1: 10, 2: 20, default: 0};
  end
endmodule
module explicit_type_dimension;
  import explicit_dimensions_q::*;
  import explicit_dimensions_p::Index;
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{1'd1 + 1'd1: 10, 0: 20};
  end
endmodule
module explicit_reverse_dimension;
  import explicit_dimensions_p::*;
  import explicit_dimensions_q::Size;
  int a[Size];
  initial begin
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{1'd1 + 1'd1: 10, 0: 20};
  end
endmodule
module comma_import_types;
  import explicit_types_p::Index, explicit_types_q::*;
  int a[Index];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    a = '{1: 10, 2: 20};
  end
endmodule
