package continuous_types;
  typedef bit [3:0] Index;
  typedef int Map[bit [1:0]];
  typedef Map Maps[2];
endpackage
module continuous_index_types;
  localparam int I = 1;
  int narrow[bit [1:0]], wide[continuous_types::Index];
  int context_positive[continuous_types::Index];
  int context_negative[continuous_types::Index];
  int signed_positive[logic signed [3:0]];
  int signed_negative[logic signed [3:0]];
  int fixed_positive[-1:15], fixed_negative[-1:15];
  continuous_types::Maps selected;
  continuous_types::Maps nested;
  assign narrow = '{1: 10, 5: 20}; // expect-error at columns 28
  assign wide = '{1: 10, 5: 20};
  assign context_positive = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 48
  assign context_negative = '{1'd1 + 1'd1: 10, 0: 20};
  assign signed_positive = '{4'shF: 10, -1: 20}; // expect-error at columns 41
  assign signed_negative = '{4'shF: 10, 1: 20};
  assign fixed_positive = '{4'shF: 10, -1: 20, default: 0}; // expect-error at columns 40
  assign fixed_negative = '{4'shF: 10, 4'hF: 20, default: 0};
  assign selected[0] = '{1: 10, 5: 20}; // expect-error at columns 33
  assign selected[1] = '{1: 10, 2: 20};
  assign nested = '{0: '{1: 10, 5: 20}, default: continuous_types::Map'{default: 0}}; // expect-error at columns 33
endmodule
