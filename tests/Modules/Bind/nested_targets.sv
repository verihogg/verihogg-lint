module host(clk);
  input logic clk;
  module stage(input logic clk);
    module remote_dut(input logic clk); endmodule
    remote_dut dut_i(.clk);
    bind remote_dut remote_monitor local_monitor_i(.clk);
    bind remote_dut : dut_i remote_monitor list_monitor_i(.clk);
    if (1) begin : gen_monitor
      bind dut_i remote_monitor generated_monitor_i(.clk);
    end
  endmodule
  stage stage_i(.clk);
endmodule
bind remote_dut remote_monitor global_monitor_i(.clk);
