module body_local;
  localparam type Index = bit [3:0];
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module body_parameter #();
  parameter type Index = bit [3:0];
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module port_local #(localparam type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module port_list #(localparam type Base = bit [3:0], Index = Base);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module port_inherited #(localparam int N = 1, type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module port_inherited_explicit #(localparam type Base = int, type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{'1: 10, 15: 20}; // expect-error at columns 19
    a = '{'1: 10, 1: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
    a = '{1: 10, 5: 20};
  end
endmodule

module nested_local;
  initial begin : outer
    localparam int W = 4;
    localparam type Base = bit [W-1:0];
    begin
      localparam type Index = Base;
      int a[Index];
      a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 30
      a = '{1'd1 + 1'd1: 10, 0: 20};
    end
  end
endmodule
