module timing_target_contexts(output int port_array[8]);
  bit clk;
  localparam int I = 1;
  typedef int IndexMap[bit [3:0]];
  int a[2][bit [3:0]];
  initial begin
    port_array = #1 '{I+1:10, 2:20, default:0}; // expect-error at columns 31
    port_array = #1 '{I+1:10, 3:20, default:0};
    a[0] = #1 '{1:10, 17:20}; // expect-error at columns 23
    a[0] = #1 '{1:10, 2:20};
    a[1] <= @(posedge clk) '{1:10, 17:20}; // expect-error at columns 36
    a[1] <= @(posedge clk) '{1:10, 2:20};
    a = #1 '{0:'{1:10, 17:20}, default:IndexMap'{default:0}}; // expect-error at columns 24
    a = #1 '{0:'{1:10, 2:20}, default:IndexMap'{default:0}};
  end
endmodule
