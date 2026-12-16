module typed_pattern_targets;
  localparam int I = 1;
  typedef int Row[4];
  typedef Row Rows[2];
  int a[4];
  int b[2][4];
  initial begin
    a = Row'{I: 10, 1: 20, default: 0}; // expect-error at columns 21
    a = Row'{I: 10, 2: 20, default: 0};
    b = Rows'{0: '{I: 10, 1: 20, default: 0}, default: Row'{default: 0}}; // expect-error at columns 27
  end
endmodule
