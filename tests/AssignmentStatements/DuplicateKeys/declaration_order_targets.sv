int wide[bit [3:0]];
int narrow[bit [1:0]];

module declaration_order_targets;
  initial begin
    wide = '{1:10, 5:20};
    wide = '{1:10, 17:20}; // expect-error at columns 20
    narrow = '{1:10, 5:20}; // expect-error at columns 22
    narrow = '{1:10, 3:20};
  end
  int wide[bit [1:0]];
  int narrow[bit [3:0]];
  initial begin
    wide = '{1:10, 5:20}; // expect-error at columns 20
    wide = '{1:10, 3:20};
    narrow = '{1:10, 5:20};
    narrow = '{1:10, 17:20}; // expect-error at columns 22
  end
endmodule
