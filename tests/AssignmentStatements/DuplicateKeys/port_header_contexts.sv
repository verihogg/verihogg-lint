module port_defaults(
  input var int a[4] = '{1 + 1: 10, 2: 20, default: 0}, // expect-error at columns 37
  b[4] = '{1 + 1: 10, 1: 20, default: 0}
);
endmodule
module reference_port(ref int a[4]);
  localparam int I = 1;
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
  end
endmodule
module reference_port_top;
  int a[4];
  reference_port instance_name(a);
endmodule
module completed_nonansi_port(a);
  output [3:0] a[2];
  reg [3:0] a[2];
  localparam int I = 1;
  initial begin
    a[0] = '{I: 1, 1: 0, default: 0}; // expect-error at columns 20
    a[1] = '{I: 1, 2: 0, default: 0};
  end
endmodule
module shadowed_port_type #(localparam type Index = bit [3:0])(
  output var int a[Index]
);
  initial begin : inner
    localparam type Index = bit [1:0];
    a = '{1: 10, 5: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
  end
endmodule
