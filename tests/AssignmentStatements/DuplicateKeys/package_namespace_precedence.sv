package original_package;
  localparam int K = 1;
  typedef bit [1:0] T;
endpackage
package imported_package;
  import original_package::K;
  localparam int I = K;
  typedef original_package::T T;
endpackage
class original_package;
  localparam int K = 3;
  typedef bit [3:0] T;
endclass
module package_namespace_precedence;
  int a[4];
  int b[imported_package::T];
  initial begin
    a = '{imported_package::I: 10, 1: 20, default: 0}; // expect-error at columns 36
    a = '{imported_package::I: 10, 2: 20, default: 0};
    b = '{1: 10, 5: 20}; // expect-error at columns 18
    b = '{1: 10, 2: 20};
    a = '{original_package::K: 10, 1: 20, default: 0};
  end
endmodule
