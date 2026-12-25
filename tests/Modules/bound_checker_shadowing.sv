module monitor(input logic clk, en, rst_n); endmodule

module verification_dut(input logic clk, en, rst_n);
  checker monitor(input logic clk, en, rst_n); endchecker
endmodule

module design_dut(input logic clk, en, rst_n); endmodule

bind verification_dut monitor bound_checker_i(clk, en, rst_n);
bind design_dut monitor bound_module_i(clk, en, rst_n);
