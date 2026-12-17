module timing_controls;
  bit clk;
  int a[bit [3:0]];
  int banks[2][bit [3:0]];
  initial begin
    a = #1 '{1:10, 17:20}; // expect-error at columns 20
    a = #1 '{1:10, 2:20};
    banks[0] <= @(posedge clk) '{1:10, 17:20}; // expect-error
    a = repeat (2) @(posedge clk) '{1:10, 17:20}; // expect-error at columns 43
    #1 a = '{1:10, 17:20}; // expect-error at columns 20
  end
endmodule
