module continuous_ansi_ports(
  output wire [3:0] a, b,
  output [3:0] implicit_net, clean_net,
  inout wire [3:0] bidirectional,
  output var int values[4],
  output logic [3:0] selected[2]
);
  localparam int I = 1;
  assign a = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
  assign b = '{I: 1, 2: 0, default: 0};
  assign implicit_net = '{I: 1, 1: 0, default: 0}; // expect-error at columns 33
  assign clean_net = '{I: 1, 2: 0, default: 0};
  assign bidirectional = '{I: 1, 1: 0, default: 0}; // expect-error at columns 34
  assign values = '{I: 10, 1: 20, default: 0}; // expect-error at columns 28
  assign selected[0] = '{I: 1, 1: 0, default: 0}; // expect-error at columns 32
  assign selected[1] = '{I: 1, 2: 0, default: 0};
endmodule
module continuous_nonansi_ports(a, b, c, d);
  inout signed [3:0] a, b;
  output [3:0] c, d;
  wire [3:0] c, d;
  localparam int I = 1;
  assign a = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
  assign b = '{I: 1, 2: 0, default: 0};
  assign c = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
  assign d = '{I: 1, 2: 0, default: 0};
endmodule
