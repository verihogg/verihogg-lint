module atomic_pattern_targets;
  localparam int I = 1;
  int integers;
  byte bytes;
  shortint shorts;
  longint longs;
  integer four_state;
  time timestamp;
  typedef int Atom;
  Atom alias_value;
  int packed_array[2];
  initial begin
    integers = '{I: 1, 1: 0, default: 0}; // expect-error at columns 24
    integers = '{I: 1, 2: 0, default: 0};
    bytes = '{I: 1, 1: 0, default: 0}; // expect-error at columns 21
    shorts = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
    longs = '{I: 1, 1: 0, default: 0}; // expect-error at columns 21
    four_state = '{I: 1, 1: 0, default: 0}; // expect-error at columns 26
    timestamp = '{I: 1, 1: 0, default: 0}; // expect-error at columns 25
    alias_value = '{I: 1, 1: 0, default: 0}; // expect-error at columns 27
    packed_array = '{0: '{I: 1, 1: 0, default: 0}, default: '{default: 0}}; // expect-error at columns 33
    integers = int'{I: 1, 1: 0, default: 0}; // expect-error at columns 27
    integers = int'{I: 1, 2: 0, default: 0};
  end
endmodule
