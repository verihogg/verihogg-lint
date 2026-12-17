package target_rows;
  typedef int Row[4];
endpackage

module aggregate_targets;
  localparam int I = 1;
  target_rows::Row initialized = '{I: 10, 1: 20, default: 0}; // expect-error
  target_rows::Row selected[2];
  initial begin
    selected[0] = '{I: 10, 1: 20, default: 0}; // expect-error at columns 28
    selected[1] <= '{I: 10, 2: 20, default: 0};
  end
endmodule
