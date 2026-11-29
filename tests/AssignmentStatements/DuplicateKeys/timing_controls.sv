module timing_controls;
  bit clk;
  typedef bit [3:0] Index;
  typedef int Row[8];
  localparam int I = 1;
  int a[Index];
  int b[8];
  initial begin
    a = #1 '{1:10, 17:20};
    a = #1 '{1:10, 2:20};
    a <= #1 '{1:10, 17:20};
    a <= #1 '{1:10, 2:20};
    a = @(posedge clk) '{1:10, 17:20};
    a = @(posedge clk) '{1:10, 2:20};
    a <= @(posedge clk) '{1:10, 17:20};
    a <= @(posedge clk) '{1:10, 2:20};
    a = repeat (2) @(posedge clk) '{1:10, 17:20};
    a = repeat (2) @(posedge clk) '{1:10, 2:20};
    a <= repeat (2) @(posedge clk) '{1:10, 17:20};
    a <= repeat (2) @(posedge clk) '{1:10, 2:20};
    #1 a = '{1:10, 17:20};
    #1 a = '{1:10, 2:20};
    b = #1 '{I+1:10, 2:20, default:0};
    b = #1 '{I+1:10, 3:20, default:0};
    b = #1 Row'{I+1:10, 2:20, default:0};
    b = #1 Row'{I+1:10, 3:20, default:0};
  end
endmodule
