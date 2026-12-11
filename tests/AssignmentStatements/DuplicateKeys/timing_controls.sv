module timing_controls;
  bit clk;
  typedef bit [3:0] Index;
  typedef int Row[8];
  localparam int I = 1;
  int a[Index];
  int b[8];
  initial begin
    a = #1 '{1:10, 17:20}; // expect-error at columns 20
    a = #1 '{1:10, 2:20};
    a <= #1 '{1:10, 17:20}; // expect-error at columns 21
    a <= #1 '{1:10, 2:20};
    a = @(posedge clk) '{1:10, 17:20}; // expect-error at columns 32
    a = @(posedge clk) '{1:10, 2:20};
    a <= @(posedge clk) '{1:10, 17:20}; // expect-error at columns 33
    a <= @(posedge clk) '{1:10, 2:20};
    a = repeat (2) @(posedge clk) '{1:10, 17:20}; // expect-error at columns 43
    a = repeat (2) @(posedge clk) '{1:10, 2:20};
    a <= repeat (2) @(posedge clk) '{1:10, 17:20}; // expect-error at columns 44
    a <= repeat (2) @(posedge clk) '{1:10, 2:20};
    #1 a = '{1:10, 17:20}; // expect-error at columns 20
    #1 a = '{1:10, 2:20};
    b = #1 '{I+1:10, 2:20, default:0}; // expect-error at columns 22
    b = #1 '{I+1:10, 3:20, default:0};
    b = #1 Row'{I+1:10, 2:20, default:0}; // expect-error at columns 25
    b = #1 Row'{I+1:10, 3:20, default:0};
  end
endmodule
