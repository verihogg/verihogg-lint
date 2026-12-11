package unit_constants;
  localparam int W = 4;
  localparam int I = 1;
endpackage
localparam [3:0] WIDTH = unit_constants::W;
localparam int I = 1;
typedef int UnitRow[WIDTH];
localparam type UnitIndex = bit [WIDTH-1:0];
package unit_scope_package;
  localparam int I = 2;
  localparam int K = I;
endpackage
module compilation_unit_pattern_types;
  UnitRow a;
  int b[UnitIndex];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
    b = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    b = '{1'd1 + 1'd1: 10, 0: 20};
    a = '{unit_scope_package::K: 10, 2: 20, default: 0}; // expect-error at columns 38
    a = '{unit_scope_package::K: 10, 1: 20, default: 0};
  end
endmodule
