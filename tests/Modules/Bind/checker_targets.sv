package checker_pkg;
  checker monitor(input logic clk); endchecker
endpackage

module checker_target(input logic clk);
  checker monitor(input logic clk); endchecker
endmodule

module imported_target(input logic clk);
  import checker_pkg::monitor;
endmodule

module plain_target(input logic clk); endmodule
