module inferred_unbased_dependencies;
  localparam Initial = '1;
  localparam Copy = Initial;
  localparam logic [63:0] Widened = Copy;
  localparam signed Negative = '1;
  localparam logic [63:0] SignExtended = Negative;
  int a[bit [63:0]];
  initial begin
    a = '{Widened:10, 64'h00000000ffffffff:20}; // expect-error at columns 23
    a = '{Widened:10, 64'hffffffffffffffff:20};
    a = '{SignExtended:10, 64'hffffffffffffffff:20}; // expect-error at columns 28
    a = '{SignExtended:10, 64'h00000000ffffffff:20};
  end
endmodule
