package p;
  typedef bit [1:0] T;
  localparam int K = 1;
endpackage
class C;
  typedef bit [3:0] T;
  localparam int K = 3;
endclass
localparam int p = 7;
module m;
  int a[p::T];
  int b[4];
  initial begin
    a = '{1:10,5:20}; // expect-error at columns 16
    a = '{1:10,2:20};
    b = '{p::K:10,1:20,default:0}; // expect-error at columns 19
    b = '{p::K:10,2:20,default:0};
  end
endmodule
