module monitor(input logic clk, en, rst_n); endmodule

module verification_host(input logic clk, en, rst_n);
  checker monitor(input logic clk, en, rst_n); endchecker
  monitor checker_i(clk, en, rst_n);
endmodule

module design_host(input logic clk, en, rst_n);
  monitor module_i(clk, en, rst_n);
endmodule
