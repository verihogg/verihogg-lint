module pattern_contexts;
  localparam int I = 1;
  int initialized[4] = '{I: 1, 1: 2, default: 0}; // expect-error at columns 32
  typedef int Row[2];
  int nested[2][2];
  logic [3:0] packed_array;
  initial begin
    nested = '{0: '{I: 1, 1: 2, default: 0}, default: Row'{default: 0}}; // expect-error at columns 27
    packed_array = '{I: 1, 1: 0, default: 0}; // expect-error at columns 28
  end
endmodule
