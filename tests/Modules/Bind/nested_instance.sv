module host(clk);
  input logic clk;
  module remote_dut(input logic clk); endmodule
  remote_dut dut_i(.clk);
  if (1) begin : gen_monitor
    bind dut_i remote_monitor monitor_i(.clk);
  end
endmodule
