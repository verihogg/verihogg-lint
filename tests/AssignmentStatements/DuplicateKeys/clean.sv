module clean;
  struct { int x, y; } first, second;
  int values[4];
  int positional[2];
  int repeated[4];
  int by_type[2];
  initial begin
    first = '{x: 0, y: 1};
    second = '{x: 2, y: 3};
    values = '{0: 1, 1: 2, default: 0};
    positional = '{1, 1};
    repeated = '{4{1}};
    by_type = '{int: 1, default: 0};
  end
endmodule
