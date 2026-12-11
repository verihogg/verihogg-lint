module nested;
  typedef struct { int x, y; } pair_t;
  struct { pair_t left, right; } value;
  initial value = '{
    left: '{x: 0, y: 1, x: 2}, // expect-error at columns 25
    left: '{x: 0, y: 1}, // expect-error at columns 5
    right: '{x: 0, y: 1}
  };
endmodule
