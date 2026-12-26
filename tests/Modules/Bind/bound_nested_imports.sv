package values_pkg;
  localparam int WIDTH = 8;
endpackage

package types_pkg;
  typedef logic remote_monitor;
endpackage

package checkers_pkg;
  checker remote_monitor(input logic clk); endchecker
endpackage

module bench(input logic clk);
  `include "nested_bind_import_targets.svh"
  module remote_monitor(input logic clk); endmodule
  wildcard_dut wildcard_i(.clk);
  typedef_dut typedef_i(.clk);
  checker_dut checker_target_i(.clk);

  bind wildcard_i remote_monitor wildcard_monitor_i(.clk);
  bind typedef_i remote_monitor typedef_monitor_i(.clk);
  bind checker_target_i remote_monitor checker_i(.clk);
endmodule
