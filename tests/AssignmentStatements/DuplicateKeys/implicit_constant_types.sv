module implicit_constant_types;
  localparam [3:0] U = 4'shF;
  localparam signed [3:0] S = 4'hF;
  localparam signed Inferred = 4'hF;
  localparam unsigned Positive = -1;
  localparam [7:4] Shifted = '1;
  localparam [1:0][1:0] Multi = '1;
  localparam [3:0] W = 4;
  typedef bit [W-1:0] Index;
  int fixed_values[-16:31];
  int wide[bit [63:0]];
  int indexed[Index];
  initial begin
    fixed_values = '{U: 10, 15: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{U: 10, -1: 20, default: 0};
    fixed_values = '{S: 10, -1: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{S: 10, 15: 20, default: 0};
    fixed_values = '{Inferred: 10, -1: 20, default: 0}; // expect-error at columns 36
    fixed_values = '{Inferred: 10, 15: 20, default: 0};
    fixed_values = '{Shifted[7]: 10, 1: 20, default: 0}; // expect-error at columns 38
    fixed_values = '{Shifted[7]: 10, 0: 20, default: 0};
    fixed_values = '{Multi: 10, 15: 20, default: 0}; // expect-error at columns 33
    wide = '{Positive: 10, 32'hffffffff: 20}; // expect-error at columns 28
    wide = '{Positive: 10, 64'hffffffffffffffff: 20};
    indexed = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 34
    indexed = '{1'd1 + 1'd1: 10, 0: 20};
  end
  initial begin
    localparam signed [3:0] U = 4'hF;
    fixed_values = '{U: 10, -1: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{U: 10, 15: 20, default: 0};
  end
endmodule
