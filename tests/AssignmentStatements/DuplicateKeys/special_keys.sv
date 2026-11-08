module special_keys;
  int first[2], second[2];
  initial begin
    first = '{int: 1, int: 2};
    second = '{default: 0, default: 1};
  end
endmodule
