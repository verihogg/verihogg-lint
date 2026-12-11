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
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
    a = '{I + 1: 10, 2: 20, default: 0}; // expect-error at columns 22
    a = '{I + 1: 10, 3: 20, default: 0};
    begin : inner
      localparam int I = 3;
      a = '{I: 10, 3: 20, default: 0}; // expect-error at columns 20
      a = '{I: 10, 1: 20, default: 0};
    end
  end
endmodule
module explicit_value_last;
  import explicit_values_q::*;
  import explicit_values_p::I;
  int a[4];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
  end
endmodule
module explicit_other_package;
  import explicit_values_p::*;
  import explicit_values_q::I;
  int a[4];
  initial begin
    a = '{I: 10, 2: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 1: 20, default: 0};
  end
endmodule
module repeated_same_import;
  import explicit_values_p::*;
  import explicit_values_p::I;
  import explicit_values_p::I;
  int a[4];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
  end
endmodule
module ambiguous_imports_independent;
  import explicit_values_p::*;
  import explicit_values_q::*;
  localparam int K = 1;
  int a[4];
  initial begin
    a = '{K: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{K: 10, 2: 20, default: 0};
  end
endmodule
module comma_import_values;
  import explicit_values_q::*, explicit_values_p::I;
  int a[4];
  initial begin
    a = '{I: 10, 1: 20, default: 0}; // expect-error at columns 18
    a = '{I: 10, 2: 20, default: 0};
  end
endmodule
