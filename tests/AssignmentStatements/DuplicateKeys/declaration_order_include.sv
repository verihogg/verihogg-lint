module declaration_order_include;
  localparam int I = 1, W = 4;
  initial begin : named
`include "declaration_order_bindings.svh"
    a = '{K:10, 1:20, default:0};
    a = '{K:10, 2:20, default:0};
    values = '{1:10, 17:20};
    values = '{1:10, 5:20};
  end
  initial begin
`include "declaration_order_bindings.svh"
    a = '{K:10, 1:20, default:0};
    a = '{K:10, 2:20, default:0};
    values = '{1:10, 17:20};
    values = '{1:10, 5:20};
  end
endmodule
