module explicit_default #(localparam int N = 1, parameter type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{'1: 10, 15: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module short_required #(type Index);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module overridden_type_arguments;
  explicit_default #(.Index(bit [7:0])) explicit_default_instance();
  short_required #(.Index(bit [7:0])) short_required_instance();
endmodule
