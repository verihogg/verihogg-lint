module bench(input logic clk, en, rst_n);
  module dut(input logic clk, en, rst_n); endmodule
  module monitor(input logic clk, en, rst_n); endmodule

  module checker_dut(input logic clk, en, rst_n);
    checker monitor(input logic clk, en, rst_n); endchecker
  endmodule

  dut dut_i(.clk, .en, .rst_n);
  checker_dut checker_dut_i(.clk, .en, .rst_n);

  bind dut monitor by_type_i(clk, en, rst_n);
  bind dut_i monitor by_instance_i(clk, en, rst_n);
  bind dut : dut_i monitor by_list_i(clk, en, rst_n);
  bind checker_dut_i monitor actual_checker_i(clk, en, rst_n);
endmodule
