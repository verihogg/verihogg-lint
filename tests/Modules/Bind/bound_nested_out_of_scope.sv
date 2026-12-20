module bench(input logic clk);
  `include "nested_bind_target.svh"
  module other_scope;
    module remote_monitor(input logic clk); endmodule
  endmodule
  module local_check(input logic clk); endmodule
  nested_dut dut_i(.clk);
  bind remote_dut remote_monitor monitor_i(.clk); // Uses the external module.
  bind dut_i local_check check_i(.clk); // Uses the checker in the target.
endmodule
