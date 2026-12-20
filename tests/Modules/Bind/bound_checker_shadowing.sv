module monitor(input logic clk); endmodule

bind checker_target monitor local_checker_i(.clk);
bind imported_target monitor imported_checker_i(.clk);
bind plain_target monitor bound_module_i(.clk);
