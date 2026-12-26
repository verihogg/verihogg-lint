bind remote_dut remote_monitor target_remote_i(.clk);

module monitored(input logic clk);
endmodule

module bench(input logic clk);
  remote_dut monitored(.clk);
  bind monitored remote_monitor instance_remote_i(.clk);
endmodule
