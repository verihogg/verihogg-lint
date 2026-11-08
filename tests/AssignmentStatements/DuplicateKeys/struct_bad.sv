module struct_bad;
  struct { int x, y; } value;
  initial value = '{
    x: 0,
    x: 1,
    x: 2,
    y: 0,
    y: 1
  };
endmodule
