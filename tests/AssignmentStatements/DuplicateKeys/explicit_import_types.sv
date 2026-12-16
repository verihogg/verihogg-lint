package explicit_types_p;
  typedef bit [1:0] Index;
endpackage
package explicit_types_q;
  typedef bit [3:0] Index;
endpackage

module explicit_wider_type;
  import explicit_types_p::*, explicit_types_q::Index;
  int a[Index];
  initial begin
    a = '{1: 10, 5: 20};
    a = '{1: 10, 17: 20}; // expect-error at columns 18
  end
endmodule
