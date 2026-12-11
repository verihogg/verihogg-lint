package nonansi_port_types;
  typedef int Row[4];
endpackage
module nonansi_port_targets(a, b, c, d, e, f);
  output int a[4], b[4];
  output logic [3:0] c, d;
  output var nonansi_port_types::Row e, f;
  localparam int I = 1;
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    b = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    b = '{I: 10, 2: 20, default: 0};
    c = '{I: 1, 1: 0, default: 0}; // expect-error at columns 17
    d = '{I: 1, 1: 0, default: 0}; // expect-error at columns 17
    d = '{I: 1, 2: 0, default: 0};
    e = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    f = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
  end
endmodule
module nonansi_split_targets(a, b, c);
  output a, b, c;
  int a[4];
  reg [3:0] b, c;
  localparam int I = 1;
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    b = '{I: 1, 1: 0, default: 0}; // expect-error at columns 17
    c = '{I: 1, 2: 0, default: 0};
  end
endmodule
