module host(input logic clk);
  extern module sub(input logic clk);
  module sub(input logic clk); endmodule
  sub dut_i(.clk);
  bind sub remote_monitor type_monitor_i(.clk);
  bind dut_i remote_monitor instance_monitor_i(.clk);
endmodule
