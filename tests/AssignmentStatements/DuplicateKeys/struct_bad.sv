module struct_bad;
  struct { int x, y; } value;
  initial value = '{
    x: 0,
    x: 1, // expect-error at columns 5
    x: 2, // expect-error at columns 5
    y: 0,
    y: 1 // expect-error at columns 5
  };
endmodule
