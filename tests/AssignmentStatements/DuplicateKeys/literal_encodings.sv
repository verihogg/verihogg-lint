module literal_encodings;
  int fixed_values[4];
  int wide[bit [63:0]];
  initial begin
    fixed_values = '{1'b0: 10, 0: 20, default: 0}; // expect-error at columns 32
    fixed_values = '{1'b1: 10, 1'h1: 20, default: 0}; // expect-error at columns 32
    fixed_values = '{1'b0: 10, 1: 20, default: 0};
    fixed_values = '{1'b1: 10, 0: 20, default: 0};
    wide = '{('sd2147483648 >>> 1): 10, 1073741824: 20}; // expect-error at columns 41
    wide = '{('sd2147483648 >>> 1): 10, 64'hffffffffc0000000: 20};
    wide = '{('sd4294967296 >>> 1): 10, 2147483648: 20}; // expect-error at columns 41
    wide = '{('sd4294967296 >>> 1): 10, 64'hffffffff80000000: 20};
    wide = '{('sh80000000 >>> 1): 10, 64'hffffffffc0000000: 20}; // expect-error at columns 39
    fixed_values = '{1'B0: 10, 0: 20, default: 0}; // expect-error at columns 32
    fixed_values = '{1'B1: 10, 1: 20, default: 0}; // expect-error at columns 32
    fixed_values = '{1'B0: 10, 1: 20, default: 0};
    fixed_values = '{1'B1: 10, 0: 20, default: 0};
  end
endmodule
