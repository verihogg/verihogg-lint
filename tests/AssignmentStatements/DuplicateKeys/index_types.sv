module index_types;
  int wide[bit [127:0]];
  int narrow[bit [1:0]];
  initial begin
    wide = '{128'd1: 1, 1: 2};
    wide = '{128'h10000000000000001: 1, 1: 2};
    narrow = '{1: 1, 5: 2};
    narrow = '{1: 1, 6: 2};
  end
endmodule
