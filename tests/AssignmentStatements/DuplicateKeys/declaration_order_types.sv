module declaration_order_types;
  typedef bit [1:0] Index;
  typedef bit [3:0] Base;
  localparam int W = 4;
  int a[16];
  initial begin : late
    localparam Index K = 5;
    typedef bit [3:0] Index;
    localparam Index J = 5;
    a = '{K:10, 1:20, default:0}; // expect-error at columns 17
    a = '{K:10, 5:20, default:0};
    a = '{J:10, 5:20, default:0}; // expect-error at columns 17
    a = '{J:10, 1:20, default:0};
  end
  initial begin : early
    typedef bit [3:0] Index;
    localparam Index K = 5;
    a = '{K:10, 5:20, default:0}; // expect-error at columns 17
    a = '{K:10, 1:20, default:0};
  end
  initial begin : aliases
    typedef Base First;
    typedef First Alias;
    typedef bit [1:0] Base;
    int values[Alias];
    values = '{1:10, 17:20}; // expect-error at columns 22
    values = '{1:10, 5:20};
  end
  initial begin : ranges
    typedef logic signed [W-1:0] Range;
    localparam int W = 2;
    int values[Range];
    values = '{1:10, 17:20}; // expect-error at columns 22
    values = '{1:10, 5:20};
  end
  initial begin : type_parameter
    localparam type Range = bit [W-1:0];
    localparam int W = 2;
    int values[Range];
    values = '{1:10, 17:20}; // expect-error at columns 22
    values = '{1:10, 5:20};
  end
endmodule
