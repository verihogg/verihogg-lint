module atomic_pattern_targets;
  localparam int I = 1;
  int integers;
  byte bytes;
  typedef int Atom;
  Atom alias_value;
  initial begin
    integers = '{I: 1, 1: 0, default: 0}; // expect-error at columns 24
    integers = '{I: 1, 2: 0, default: 0};
    bytes = '{I: 1, 1: 0, default: 0}; // expect-error at columns 21
    alias_value = '{I: 1, 1: 0, default: 0}; // expect-error at columns 27
    integers = int'{I: 1, 1: 0, default: 0}; // expect-error at columns 27
    integers = int'{I: 1, 2: 0, default: 0};
  end
endmodule
