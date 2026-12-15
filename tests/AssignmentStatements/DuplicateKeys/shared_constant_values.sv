package shared_values_p;
  localparam bit [127:0] WIDE = 128'h10000000000000000000000000000001;
  localparam int BASE = 1;
  localparam int NEXT = BASE + 1;
endpackage
package shared_values_q;
  localparam int I = shared_values_p::NEXT;
endpackage
module shared_constant_values;
  import shared_values_p::*;
  localparam int I = shared_values_q::I;
  typedef bit [1:0] Index;
  int a[Index];
  int b[8];
  initial begin
    a = '{I:10, 2:20}; // expect-error at columns 17
    a = '{I:10, 3:20};
    a = '{I:10, 6:20}; // expect-error at columns 17
    b = '{I:10, 2:20, default:0}; // expect-error at columns 17
    b = '{I:10, 6:20, default:0};
    a = '{WIDE:10, 1:20}; // expect-error at columns 20
    a = '{WIDE:10, 2:20};
    begin
      localparam int EARLY = I;
      localparam int I = 3;
      localparam int AFTER = I;
      a = '{EARLY:10, 2:20}; // expect-error at columns 23
      a = '{EARLY:10, 3:20};
      a = '{AFTER:10, 3:20}; // expect-error at columns 23
      a = '{AFTER:10, 2:20};
    end
    a = '{I:10, 2:20}; // expect-error at columns 17
    b = '{shared_values_q::I:10, 2:20, default:0}; // expect-error at columns 34
    b = '{shared_values_q::I:10, 3:20, default:0};
  end
endmodule
