module index_types;
  int wide[bit [127:0]];
  int narrow[bit [1:0]];
  initial begin
    wide = '{128'd1: 1, 1: 2}; // expect-error at columns 25: both keys represent 1 in the wide index
    wide = '{128'h10000000000000001: 1, 1: 2};
    narrow = '{1: 1, 5: 2}; // expect-error at columns 22: 5 truncates to 1 in a two-bit index
    narrow = '{1: 1, 6: 2};
  end
endmodule
