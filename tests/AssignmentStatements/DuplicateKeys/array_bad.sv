module array_bad;
  int values[4];
  initial values = '{
    3: 0,
    32'd3: 1, // expect-error at columns 5
    (1 + 2): 2, // expect-error at columns 5
    default: 0
  };
endmodule
