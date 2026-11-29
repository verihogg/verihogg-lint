module array_bad;
  int values[4];
  initial values = '{
    3: 0,
    32'd3: 1,
    (1 + 2): 2,
    default: 0
  };
endmodule
