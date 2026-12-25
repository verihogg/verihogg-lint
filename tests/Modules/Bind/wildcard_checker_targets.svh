module signal_dut(input logic clk);
  import monitors_pkg::*;
  logic remote_monitor;
endmodule

module checker_dut(input logic clk);
  import monitors_pkg::*;
  remote_monitor local_checker_i(.clk);
endmodule
