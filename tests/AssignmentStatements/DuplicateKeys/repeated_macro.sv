`define DUPLICATE_KEYS '{1: 10, 5: 20}
module repeated_macro;
  int narrow[bit [1:0]];
  int wide[bit [3:0]];
  initial begin
    narrow = `DUPLICATE_KEYS;
    wide = `DUPLICATE_KEYS;
  end
endmodule
`undef DUPLICATE_KEYS
