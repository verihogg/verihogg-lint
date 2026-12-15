module typed_pattern_targets;
  localparam int I = 1;
  typedef int Row[4];
  typedef Row Rows[2];
  typedef struct { int x, y; } Pair;
  int a[4];
  int b[2][4];
  Pair p;
  initial begin
    a = Row'{I: 10, 1: 20, default: 0}; // expect-error at columns 21
    a = Row'{I: 10, 2: 20, default: 0};
    b = Rows'{0: '{I: 10, 1: 20, default: 0}, default: Row'{default: 0}}; // expect-error at columns 27
    b = Rows'{'{I: 10, 1: 20, default: 0}, '{default: 0}}; // expect-error at columns 24
    a = Row'{1, 1, 1, 1};
    p = Pair'{x: 1, x: 2, y: 0}; // expect-error at columns 21
    p = Pair'{x: 1, y: 1};
    a = Row'{default: 1, default: 2}; // expect-error at columns 26
  end
endmodule
