package monitors_pkg;
  checker remote_monitor(input logic clk); endchecker
endpackage

module bench(input logic clk);
  `include "wildcard_checker_targets.svh"
  module remote_monitor(input logic clk); endmodule
  signal_dut signal_i(.clk);
  checker_dut checker_i(.clk);

  bind signal_i remote_monitor bound_module_i(.clk);
  bind checker_i remote_monitor bound_checker_i(.clk);
endmodule
