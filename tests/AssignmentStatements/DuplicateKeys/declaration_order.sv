int shadowed_target[bit [3:0]];

module declaration_order_values;
  localparam int I = 1;
  int a[8];
  initial begin : late
    // K still refers to the outer I declared above this block.
    localparam int K = I;
    localparam int I = 2;
    a = '{K:10, 1:20, default:0}; // expect-error at columns 17
    a = '{K:10, 2:20, default:0};
  end
endmodule

module declaration_order_types;
  localparam int W = 4;
  initial begin : ranges
    typedef logic signed [W-1:0] Range;
    localparam int W = 2;
    int values[Range];
    values = '{1:10, 17:20}; // expect-error at columns 22
    values = '{1:10, 5:20};
  end
endmodule

module declaration_order_targets;
  initial begin
    shadowed_target = '{1:10, 5:20};
    shadowed_target = '{1:10, 17:20}; // expect-error
  end
  int shadowed_target[bit [1:0]];
  initial shadowed_target = '{1:10, 5:20}; // expect-error
endmodule
