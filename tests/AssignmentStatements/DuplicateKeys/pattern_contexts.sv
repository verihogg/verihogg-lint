module pattern_contexts;
  localparam int I = 1;
  int initialized[4] = '{I: 1, 1: 2, default: 0}; // expect-error at columns 32
  int atomic_value;
  initial begin
    atomic_value = int'{I: 1, 1: 0, default: 0}; // expect-error
    atomic_value = int'{I: 1, 2: 0, default: 0};
  end
endmodule
