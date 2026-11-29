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
    a = '{Ones:10, 32'hffffffff:20};
    a = '{Zeros:10, 0:20};
    a = '{Zeros:10, 1:20};
    a = '{Unsigned:10, 1:20};
    a = '{Unsigned:10, 32'hffffffff:20};
    b = '{Signed:10, 64'hffffffffffffffff:20};
    b = '{Signed:10, 64'h00000000ffffffff:20};
    indices = '{Signed[5]:10, 1:20, default:0};
    indices = '{Signed[5]:10, 0:20, default:0};
    indices = '{Zeros[31]:10, 0:20, default:0};
    indices = '{Zeros[31]:10, 1:20, default:0};
    indices = '{SignedZero[31]:10, 0:20, default:0};
    indices = '{SignedZero[31]:10, 1:20, default:0};
    indices = '{UnaryPlus:10, 1:20, default:0};
    a = '{UnaryPlus:10, 32'hffffffff:20};
    indices = '{UnaryMinus:10, 1:20, default:0};
    a = '{UnaryMinus:10, 32'hffffffff:20};
    indices = '{UnaryZero:10, 0:20, default:0};
    indices = '{UnaryZero:10, 1:20, default:0};
    a = '{Sized:10, 15:20};
    a = '{Sized:10, 1:20};
  end
endmodule
