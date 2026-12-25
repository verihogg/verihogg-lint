package monitors;
  checker monitor(input logic clk, en, rst_n);
  endchecker
endpackage

module chip(input logic clk, en, rst_n);
  module monitor(input logic clk, en, rst_n); endmodule

  module local_checks(input logic clk, en, rst_n);
    checker monitor(input logic clk, en, rst_n);
    endchecker
    monitor local_checker_i(clk, en, rst_n);
  endmodule

  module imported_checks(input logic clk, en, rst_n);
    import monitors::*;
    monitor imported_checker_i(clk, en, rst_n);
  endmodule

  module stage(input logic clk, en, rst_n);
    monitor nested_i(clk, en, rst_n);
    monitor named_i(.clk, .en, .rst_n);
  endmodule
  stage stage_i(.clk, .en, .rst_n);
  local_checks local_i(.clk, .en, .rst_n);
  imported_checks imported_i(.clk, .en, .rst_n);
endmodule
