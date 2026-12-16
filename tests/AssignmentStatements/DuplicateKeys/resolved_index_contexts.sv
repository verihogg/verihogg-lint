module resolved_index_contexts #(parameter int OVERRIDE = 4);
  int unresolved[bit [OVERRIDE-1:0]];
  int fixed_values[4];
  int selected[2][bit [3:0]];
  initial begin
    unresolved = '{1'd1 + 1'd1: 10, 0: 20};
    unresolved = '{1'd1 + 1'd1: 10, 1'd1 + 1'd1: 20}; // expect-error at columns 37
    fixed_values = '{1'd1 + 1'd1: 10, 0: 20, default: 0}; // expect-error at columns 39
    selected[0] <= '{1: 10, 17: 20}; // expect-error at columns 29
    selected[0] <= '{1: 10, 5: 20};
  end
endmodule
