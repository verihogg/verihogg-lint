module continuous_index_types;
  int narrow[bit [1:0]];
  int wide[bit [3:0]];
  int selected[2][bit [1:0]];
  assign narrow = '{1: 10, 5: 20}; // expect-error at columns 28
  assign wide = '{1: 10, 5: 20};
  assign selected[0] = '{1: 10, 5: 20}; // expect-error at columns 33
endmodule
