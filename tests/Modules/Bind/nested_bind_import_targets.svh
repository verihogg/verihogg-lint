module wildcard_dut(input logic clk);
  import values_pkg::*;
endmodule

module typedef_dut(input logic clk);
  import types_pkg::remote_monitor;
endmodule

module checker_dut(input logic clk);
  import checkers_pkg::remote_monitor;
endmodule
