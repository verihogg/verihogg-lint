package port_index_types;
  typedef bit [1:0] Narrow;
  typedef bit [3:0] Wide;
  typedef logic signed [3:0] Signed;
  typedef bit [127:0] Huge;
endpackage
module port_indices(
  output var int a[port_index_types::Narrow], b[port_index_types::Wide],
  output var int signed_keys[port_index_types::Signed],
  output var int huge_keys[port_index_types::Huge],
  output var int nested[2][port_index_types::Narrow]
);
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    b = '{1: 10, 5: 20};
    b = '{1: 10, 17: 20}; // expect-error at columns 18
    signed_keys = '{4'shF: 10, -1: 20}; // expect-error at columns 32
    signed_keys = '{4'shF: 10, 15: 20}; // expect-error at columns 32
    signed_keys = '{4'shF: 10, 1: 20};
    huge_keys = '{128'd1: 10, 1: 20}; // expect-error at columns 31
    huge_keys = '{128'h10000000000000001: 10, 1: 20};
    nested[0] = '{1: 10, 5: 20}; // expect-error at columns 26
    nested = '{0: '{1: 10, 5: 20}, default: '{default: 0}}; // expect-error at columns 28
  end
endmodule
module local_port_index #(localparam type Index = bit [3:0])(
  output var int a[Index]
);
  initial begin
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{1'd1 + 1'd1: 10, 0: 20};
  end
endmodule
module replaced_port_index #(type Index = bit [3:0])(
  output var int a[Index]
);
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule
module overridden_port_index;
  int a[bit [7:0]];
  replaced_port_index #(.Index(bit [7:0])) instance_name(a);
endmodule
