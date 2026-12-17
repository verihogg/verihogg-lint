typedef bit [3:0] HeaderIndex;
localparam int HeaderWidth = 4;

module declaration_order_port(output var int a[HeaderIndex]);
  typedef bit [1:0] HeaderIndex;
  int b[HeaderIndex];
  initial begin
    a = '{1:10, 17:20}; // expect-error at columns 17
    a = '{1:10, 5:20};
    b = '{1:10, 5:20}; // expect-error at columns 17
    b = '{1:10, 3:20};
  end
endmodule

module declaration_order_parameter #(localparam int N = HeaderWidth);
  localparam int HeaderWidth = 2;
  localparam type Index = bit [N-1:0];
  localparam type InnerIndex = bit [HeaderWidth-1:0];
  int a[Index];
  int b[InnerIndex];
  initial begin
    a = '{1:10, 17:20}; // expect-error at columns 17
    a = '{1:10, 5:20};
    b = '{1:10, 5:20}; // expect-error at columns 17
    b = '{1:10, 3:20};
  end
endmodule
