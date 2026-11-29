module nested_clean;
  typedef struct { int x, y; } pair_t;
  struct { pair_t left, right; } value;
  initial value = '{left: '{x: 0, y: 1}, right: '{x: 2, y: 3}};
endmodule
