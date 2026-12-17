package dependency_z;
  parameter int K = 1;
  localparam int W = 4;
endpackage
package dependency_a;
  localparam int I = dependency_z::K;
  localparam int J = I + 1;
  localparam type Index = bit [dependency_z::W-1:0];
endpackage
package dependency_m;
  localparam int I = dependency_a::J - 1;
  typedef dependency_a::Index Index;
  localparam Index NARROW = 17;
endpackage
module cross_package_constants;
  localparam int I = 3;
  int a[4];
  int indexed[dependency_m::Index];
  initial begin
    a = '{dependency_m::I: 10, 1: 20, default: 0}; // expect-error at columns 32
    a = '{dependency_m::I: 10, I: 20, default: 0};
    indexed = '{dependency_m::NARROW: 10, 1: 20}; // expect-error at columns 43
    indexed = '{dependency_m::NARROW: 10, 2: 20};
    indexed = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 34
    indexed = '{1'd1 + 1'd1: 10, 0: 20};
  end
endmodule
