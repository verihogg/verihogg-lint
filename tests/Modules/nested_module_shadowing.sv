module worker(input logic clk, en, rst_n); endmodule

module local_scope(input logic clk, en);
  module worker(input logic clk, en); endmodule
  worker local_i(clk, en);
endmodule

module outside_scope(input logic clk, en, rst_n);
  worker global_i(clk, en, rst_n);
endmodule
