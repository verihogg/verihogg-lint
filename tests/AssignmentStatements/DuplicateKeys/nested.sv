module nested;
  typedef struct { int x, y; } pair_t;
  struct { pair_t left, right; } value;
  struct { pair_t left, right; } clean_value;
  initial clean_value = '{left: '{x: 0, y: 1}, right: '{x: 2, y: 3}};
  initial value = '{
    left: '{x: 0, y: 1, x: 2}, // expect-error at columns 25
    left: '{x: 0, y: 1}, // expect-error at columns 5
    right: '{x: 0, y: 1}
  };
endmodule
