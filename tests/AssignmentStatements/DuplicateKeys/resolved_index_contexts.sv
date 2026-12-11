package pattern_context_types;
  localparam int WIDTH = 4;
  typedef bit [WIDTH-1:0] Index;
endpackage

module resolved_index_contexts #(parameter int OVERRIDE = 4);
  localparam int WIDTH = 4;
  typedef bit [1:0][1:0] Packed;
  typedef bit [WIDTH-1:0] Bounded;
  typedef pattern_context_types::Index Qualified;
  typedef bit [OVERRIDE-1:0] Unresolved;
  localparam Bounded KEY = 18;
  int multi[Packed], bounded[Bounded], qualified[Qualified];
  int selected[2][bit [3:0]];
  int unresolved[Unresolved];
  int fixed_values[4];
  initial begin
    multi = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 32
    multi = '{1'd1 + 1'd1: 10, 0: 20};
    multi = '{'1: 10, 15: 20}; // expect-error at columns 23
    multi = '{'1: 10, 1: 20};
    bounded = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 34
    bounded = '{1'd1 + 1'd1: 10, 0: 20};
    bounded = '{KEY: 10, 2: 20}; // expect-error at columns 26
    bounded = '{KEY: 10, 0: 20};
    qualified = '{1: 10, 17: 20}; // expect-error at columns 26
    qualified = '{1: 10, 5: 20};
    selected[0] = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 38
    selected[0] = '{1'd1 + 1'd1: 10, 0: 20};
    unresolved = '{1'd1 + 1'd1: 10, 0: 20};
    unresolved = '{1'd1 + 1'd1: 10, 1'd1 + 1'd1: 20}; // expect-error at columns 37
    fixed_values = '{1'd1 + 1'd1: 10, 0: 20, default: 0}; // expect-error at columns 39
    fixed_values = '{1'd1 + 1'd1: 10, 2: 20, default: 0};
  end
  initial begin
    localparam int WIDTH = 2;
    typedef bit [WIDTH-1:0] Local;
    localparam Local I = 5;
    int values[Local];
    values = '{I: 10, 5: 20}; // expect-error at columns 23
    values = '{I: 10, 2: 20};
  end
  int deeper[2][2][bit [3:0]];
  int package_bound[pattern_context_types::WIDTH];
  int timestamp[time];
  initial begin
    deeper[0][1] = '{1: 10, 17: 20}; // expect-error at columns 29
    deeper[0][1] = '{1: 10, 5: 20};
    selected[0] <= '{1: 10, 17: 20}; // expect-error at columns 29
    selected[0] <= '{1: 10, 5: 20};
    package_bound = '{'1: 10, 1: 20, default: 0}; // expect-error at columns 31
    package_bound = '{'1: 10, 3: 20, default: 0};
    timestamp = '{-1: 10, 64'hffffffffffffffff: 20}; // expect-error at columns 27
    timestamp = '{-1: 10, 64'hfffffffffffffffe: 20};
  end
endmodule

module shadowed_package_qualifier;
  class pattern_context_types;
    typedef bit [4:0] Index;
    localparam int WIDTH = 8;
  endclass
  typedef pattern_context_types::Index ClassIndex;
  int indexed[ClassIndex];
  int fixed_values[16];
  initial begin
    indexed = '{1: 10, 17: 20};
    fixed_values = '{pattern_context_types::WIDTH: 10, 4: 20, default: 0};
  end
endmodule

module unrelated_package_import;
  import pattern_context_types::Index;
  int pattern_context_types;
  int values[8];
  initial begin
    values = '{pattern_context_types::WIDTH: 10, 4: 20, default: 0}; // expect-error at columns 50
    values = '{pattern_context_types::WIDTH: 10, 5: 20, default: 0};
  end
endmodule
