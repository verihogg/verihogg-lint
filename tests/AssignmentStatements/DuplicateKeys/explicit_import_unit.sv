package explicit_unit_p;
  localparam int I = 1;
  typedef bit [1:0] Index;
endpackage
package explicit_unit_q;
  localparam int I = 2;
  typedef bit [3:0] Index;
endpackage
import explicit_unit_q::*;
import explicit_unit_p::I;
import explicit_unit_p::Index;
localparam int K = I + 1;
typedef Index UnitIndex;
module explicit_unit_port(
  output var int a[UnitIndex], b[UnitIndex]
);
  assign a = '{K: 10, 2: 20}; // expect-error at columns 23
  assign b = '{K: 10, 3: 20};
endmodule
module explicit_unit_local;
  int a[4];
  initial begin
    a = '{K: 10, 2: 20, default: 0}; // expect-error at columns 18
    a = '{K: 10, 3: 20, default: 0};
    begin : inner
      localparam int I = 3;
      a = '{I: 10, 3: 20, default: 0}; // expect-error at columns 20
      a = '{I: 10, 1: 20, default: 0};
    end
  end
endmodule
