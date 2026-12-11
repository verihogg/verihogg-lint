module special_keys;
  int first[2], second[2];
  initial begin
    first = '{int: 1, int: 2}; // expect-error at columns 23
    second = '{default: 0, default: 1}; // expect-error at columns 28
  end
endmodule
