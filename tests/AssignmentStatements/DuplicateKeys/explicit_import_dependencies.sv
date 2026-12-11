package explicit_deps_p;
  localparam int I = 1;
  typedef bit [1:0] Index;
endpackage
package explicit_deps_q;
  localparam int I = 2;
  localparam int K = 3;
  typedef bit [3:0] Index;
  typedef Index Alias;
endpackage
package explicit_deps_selected;
  import explicit_deps_q::*;
  import explicit_deps_p::I;
  import explicit_deps_p::Index;
  localparam int K = I + 1;
  typedef Index Alias;
  localparam Alias N = 5;
endpackage
module explicit_dependency_use;
  int a[4];
  int b[explicit_deps_selected::Alias];
  initial begin
    a = '{explicit_deps_selected::K: 10, 2: 20, default: 0}; // expect-error at columns 42
    a = '{explicit_deps_selected::K: 10, 3: 20, default: 0};
    b = '{explicit_deps_selected::N: 10, 1: 20}; // expect-error at columns 42
    b = '{explicit_deps_selected::N: 10, 2: 20};
  end
endmodule
module explicit_dependency_imports;
  import explicit_deps_selected::K;
  import explicit_deps_q::*;
  import explicit_deps_selected::Alias;
  int a[4];
  int b[Alias];
  initial begin
    a = '{K: 10, 2: 20, default: 0}; // expect-error at columns 18
    a = '{K: 10, 3: 20, default: 0};
    b = '{1: 10, 5: 20}; // expect-error at columns 18
    b = '{1: 10, 2: 20};
  end
endmodule
