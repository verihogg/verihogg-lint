module bench(input logic clk);
  `include "nested_bind_target.svh"
  module remote_monitor(input logic clk); endmodule
  nested_dut dut_i(.clk);
  bind dut_i remote_monitor monitor_i(.clk);
endmodule
