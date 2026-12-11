module waiver;
  struct { int x; } value;
  initial value = '{x: 0, x: 1}; // expect-error at columns 27
endmodule
