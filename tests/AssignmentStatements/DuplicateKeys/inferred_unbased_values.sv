module inferred_unbased_values;
  localparam Ones = '1, Zeros = '0;
  localparam unsigned Unsigned = ('1);
  localparam signed Signed = '1, SignedZero = '0;
  localparam UnaryPlus = +'1, UnaryMinus = -'1;
  localparam UnaryZero = +'0;
  localparam [0:3] Sized = '1;
  int a[bit [31:0]];
  int b[bit [63:0]];
  int indices[4];
  initial begin
    a = '{Ones:10, 1:20};
    a = '{Ones:10, 32'hffffffff:20}; // expect-error at columns 20
    a = '{Zeros:10, 0:20}; // expect-error at columns 21
    a = '{Zeros:10, 1:20};
    a = '{Unsigned:10, 1:20};
    a = '{Unsigned:10, 32'hffffffff:20}; // expect-error at columns 24
    b = '{Signed:10, 64'hffffffffffffffff:20}; // expect-error at columns 22
    b = '{Signed:10, 64'h00000000ffffffff:20};
    indices = '{Signed[5]:10, 1:20, default:0}; // expect-error at columns 31
    indices = '{Signed[5]:10, 0:20, default:0};
    indices = '{Zeros[31]:10, 0:20, default:0}; // expect-error at columns 31
    indices = '{Zeros[31]:10, 1:20, default:0};
    indices = '{SignedZero[31]:10, 0:20, default:0}; // expect-error at columns 36
    indices = '{SignedZero[31]:10, 1:20, default:0};
    indices = '{UnaryPlus:10, 1:20, default:0}; // expect-error at columns 31
    a = '{UnaryPlus:10, 32'hffffffff:20};
    indices = '{UnaryMinus:10, 1:20, default:0}; // expect-error at columns 32
    a = '{UnaryMinus:10, 32'hffffffff:20};
    indices = '{UnaryZero:10, 0:20, default:0}; // expect-error at columns 31
    indices = '{UnaryZero:10, 1:20, default:0};
    a = '{Sized:10, 15:20}; // expect-error at columns 21
    a = '{Sized:10, 1:20};
  end
endmodule
