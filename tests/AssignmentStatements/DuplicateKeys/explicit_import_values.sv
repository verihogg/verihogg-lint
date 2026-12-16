package explicit_values_p;
  localparam int I = 1;
endpackage
package explicit_values_q;
  localparam int I = 2;
endpackage

module explicit_value_first;
  import explicit_values_p::I;
  import explicit_values_q::*;
  int a[4];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error
    a = '{I: 10, 2: 20, default: 0};
  end
endmodule
