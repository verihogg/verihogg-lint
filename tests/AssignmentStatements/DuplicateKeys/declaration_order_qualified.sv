package visibility_qualified;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage
class VisibilityClass;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass

module declaration_order_qualified;
  localparam int Saved = visibility_qualified::K;
  typedef visibility_qualified::T SavedType;
  localparam type visibility_qualified = VisibilityClass;
  int a[SavedType];
  int b[4];
  initial begin
    a = '{1:10, 5:20}; // expect-error at columns 17
    a = '{1:10, 3:20};
    b = '{Saved:10, 1:20, default:0}; // expect-error at columns 21
    b = '{Saved:10, 3:20, default:0};
    b = '{visibility_qualified::K:10, 1:20, default:0};
  end
endmodule
