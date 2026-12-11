module declaration_order_values;
  localparam int I = 1;
  int a[8];
  initial begin : late
    localparam int K = I;
    localparam int I = 2;
    localparam int J = I;
    a = '{K:10, 1:20, default:0}; // expect-error at columns 17
    a = '{K:10, 2:20, default:0};
    a = '{J:10, 2:20, default:0}; // expect-error at columns 17
    a = '{J:10, 1:20, default:0};
  end
  initial begin : early
    localparam int I = 2;
    localparam int K = I;
    a = '{K:10, 2:20, default:0}; // expect-error at columns 17
    a = '{K:10, 1:20, default:0};
  end
  initial begin
    localparam int K = I;
    localparam int I = 3;
    begin : nested
      localparam int L = K + I;
      a = '{L:10, 4:20, default:0}; // expect-error at columns 19
      a = '{L:10, 3:20, default:0};
    end
  end
endmodule
