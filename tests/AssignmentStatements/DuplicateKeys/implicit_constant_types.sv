module implicit_constant_types;
  localparam [3:0] U = 4'shF;
  localparam signed [3:0] S = 4'hF;
  localparam signed Inferred = 4'hF;
  localparam unsigned Positive = -1;
  int fixed_values[-16:31];
  int wide[bit [63:0]];
  initial begin
    fixed_values = '{U: 10, 15: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{U: 10, -1: 20, default: 0};
    fixed_values = '{S: 10, -1: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{S: 10, 15: 20, default: 0};
    fixed_values = '{Inferred: 10, -1: 20, default: 0}; // expect-error at columns 36
    wide = '{Positive: 10, 32'hffffffff: 20}; // expect-error at columns 28
    wide = '{Positive: 10, 64'hffffffffffffffff: 20};
  end
endmodule
