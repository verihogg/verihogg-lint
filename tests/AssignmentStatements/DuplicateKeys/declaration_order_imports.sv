localparam int I = 1;
typedef bit [3:0] Index;
package visibility_p;
  localparam int I = 2;
  typedef bit [1:0] Index;
endpackage
package visibility_q;
  localparam int I = 3;
  typedef bit [2:0] Index;
endpackage

module declaration_order_imports;
  localparam int Before = I;
  typedef Index BeforeType;
  import visibility_p::*;
  localparam int After = I;
  typedef Index AfterType;
  int a[8];
  int before_values[BeforeType];
  int after_values[AfterType];
  initial begin
    a = '{Before:10, 1:20, default:0}; // expect-error at columns 22
    a = '{Before:10, 2:20, default:0};
    a = '{After:10, 2:20, default:0}; // expect-error at columns 21
    a = '{After:10, 1:20, default:0};
    before_values = '{1:10, 17:20}; // expect-error at columns 29
    before_values = '{1:10, 5:20};
    after_values = '{1:10, 5:20}; // expect-error at columns 28
    after_values = '{1:10, 3:20};
  end
endmodule

module declaration_order_explicit;
  localparam int Before = I;
  typedef Index BeforeType;
  import visibility_p::I, visibility_p::Index;
  import visibility_q::*;
  localparam int After = I;
  typedef Index AfterType;
  int a[8];
  int before_values[BeforeType];
  int after_values[AfterType];
  initial begin
    a = '{Before:10, 1:20, default:0}; // expect-error at columns 22
    a = '{Before:10, 2:20, default:0};
    a = '{After:10, 2:20, default:0}; // expect-error at columns 21
    a = '{After:10, 1:20, default:0};
    before_values = '{1:10, 17:20}; // expect-error at columns 29
    before_values = '{1:10, 5:20};
    after_values = '{1:10, 5:20}; // expect-error at columns 28
    after_values = '{1:10, 3:20};
  end
endmodule
