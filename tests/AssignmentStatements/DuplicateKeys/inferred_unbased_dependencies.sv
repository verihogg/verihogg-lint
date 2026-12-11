module inferred_unbased_dependencies;
  localparam Initial = ('1);
  localparam Copy = Initial;
  localparam logic [63:0] Widened = Copy;
  localparam logic [63:0] Direct = '1;
  localparam signed Negative = '1;
  localparam logic [63:0] SignExtended = Negative;
  localparam Bit = Copy[31];
  localparam Shifted = Copy >> 1;
  localparam Mixed = '1 & 2'b10;
  localparam TwoOnes = '1 & '1;
  typedef bit [63:0] Index;
  int a[Index];
  int bits[4];
  initial begin : outer
    a = '{Copy:10, 64'h00000000ffffffff:20}; // expect-error at columns 20
    a = '{Copy:10, 1:20};
    a = '{Widened:10, 64'h00000000ffffffff:20}; // expect-error at columns 23
    a = '{Widened:10, 64'hffffffffffffffff:20};
    a = '{Direct:10, 64'hffffffffffffffff:20}; // expect-error at columns 22
    a = '{Direct:10, 64'h00000000ffffffff:20};
    a = '{SignExtended:10, 64'hffffffffffffffff:20}; // expect-error at columns 28
    a = '{SignExtended:10, 64'h00000000ffffffff:20};
    bits = '{Bit:10, 1:20, default:0}; // expect-error at columns 22
    bits = '{Bit:10, 0:20, default:0};
    a = '{Shifted:10, 64'h7fffffff:20}; // expect-error at columns 23
    a = '{Shifted:10, 1:20};
    bits = '{Mixed:10, 2:20, default:0}; // expect-error at columns 24
    bits = '{Mixed:10, 1:20, default:0};
    bits = '{TwoOnes:10, 1:20, default:0}; // expect-error at columns 26
    bits = '{TwoOnes:10, 0:20, default:0};
    begin : inner
      localparam Initial = '0;
      localparam LocalCopy = Initial;
      bits = '{LocalCopy[5]:10, 0:20, default:0}; // expect-error at columns 33
      bits = '{LocalCopy[5]:10, 1:20, default:0};
      a = '{Copy:10, 64'h00000000ffffffff:20}; // expect-error at columns 22
      a = '{Copy:10, 0:20};
    end
  end
endmodule
