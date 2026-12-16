package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage

module value_parameter #(parameter int p = 7);
  // A value parameter does not shadow a package qualifier.
  typedef p::T U;
  int a[U];
  int b[4];
  initial begin
    a = '{1: 10, 5: 20}; // expect-error at columns 18
    b = '{p::K: 10, 1: 20, default: 0}; // expect-error at columns 21
  end
endmodule
