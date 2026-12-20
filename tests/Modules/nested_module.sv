module chip(input logic clk, en, rst_n);
  module worker(input logic clk, en, rst_n); endmodule

  module stage(input logic clk, en, rst_n);
    worker nested_i(clk, en, rst_n);
    worker named_i(.clk, .en, .rst_n);
  endmodule

  stage stage_i(.clk, .en, .rst_n);
endmodule
