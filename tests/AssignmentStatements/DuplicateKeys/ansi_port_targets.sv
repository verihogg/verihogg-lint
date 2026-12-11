package port_targets_types;
  typedef logic [3:0] Bits;
  typedef int Row[4];
endpackage
module ansi_port_targets(
  output int a[4], b[4],
  output logic [3:0] c, d,
  output var port_targets_types::Row e, f,
  output var logic [3:0] variable_vector, inherited_vector,
  output reg [3:0] register_vector,
  output int matrix[2][4]
);
  localparam int I = 1;
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
    b = '{I + 1: 10, 2: 20, default: 0}; // expect-error at columns 22
    b = '{I + 1: 10, 1: 20, default: 0};
    c = '{I: 1, 1: 0, default: 0}; // expect-error at columns 17
    d = '{I: 1, 1: 0, default: 0}; // expect-error at columns 17
    d = '{I: 1, 2: 0, default: 0};
    e = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    f = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    variable_vector = '{I: 1, 1: 0, default: 0}; // expect-error at columns 31
    inherited_vector = '{I: 1, 1: 0, default: 0}; // expect-error at columns 32
    register_vector = '{I: 1, 1: 0, default: 0}; // expect-error at columns 31
    matrix = '{0: '{I: 10, 1: 20, default: 0}, default: '{default: 0}}; // expect-error at columns 28
    matrix[0] = '{I: 10, 1: 20, default: 0}; // expect-error at columns 26
    matrix[1] <= '{I: 10, 2: 20, default: 0};
    begin : shadow
      typedef bit [3:0] Index;
      int a[Index];
      a = '{1: 10, 5: 20};
      a = '{1: 10, 17: 20}; // expect-error at columns 20
    end
  end
endmodule
