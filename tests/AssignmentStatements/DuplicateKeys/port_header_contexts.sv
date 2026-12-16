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
