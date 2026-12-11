module explicit_default #(parameter type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{'1: 10, 15: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module short_default #(type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{'1: 10, 15: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module explicit_required #(parameter type Index);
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
    a = '{'1: 10, 15: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module reset_to_parameter #(localparam int N = 1, parameter type Index = bit [3:0]);
  int a[Index];
  initial begin
    a = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{'1: 10, 15: 20};
    a = '{1: 10, 1: 20}; // expect-error at columns 18
  end
endmodule

module overridden_type_arguments;
  explicit_default #(.Index(bit [7:0])) explicit_default_instance();
  short_default #(.Index(bit [7:0])) short_default_instance();
  explicit_required #(.Index(bit [7:0])) explicit_required_instance();
  short_required #(.Index(bit [7:0])) short_required_instance();
  reset_to_parameter #(.Index(bit [7:0])) reset_to_parameter_instance();
endmodule
