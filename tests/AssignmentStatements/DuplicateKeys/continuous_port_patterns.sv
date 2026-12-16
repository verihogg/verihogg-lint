module continuous_ansi_ports(
  output wire [3:0] a, b,
  output logic [3:0] selected[2]
);
  localparam int I = 1;
  assign a = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
  assign b = '{I: 1, 2: 0, default: 0};
  assign selected[0] = '{I: 1, 1: 0, default: 0}; // expect-error at columns 32
endmodule

module continuous_nonansi_ports(c, d);
  output [3:0] c, d;
  wire [3:0] c, d;
  localparam int I = 1;
  assign c = '{I: 1, 1: 0, default: 0}; // expect-error at columns 22
  assign d = '{I: 1, 2: 0, default: 0};
endmodule
