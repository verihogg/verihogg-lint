module local_dut(input logic clk);
endmodule

module local_monitor(input logic clk);
endmodule

bind local_dut remote_monitor target_local_i(.clk);
bind remote_dut local_monitor bound_local_i(.clk);
bind local_dut local_monitor both_local_i(.clk);

module bench(input logic clk);
  local_dut first_i(.clk), second_i(.clk);
  bind first_i remote_monitor instance_local_i(.clk);
  bind local_dut : first_i, second_i remote_monitor list_local_i(.clk);
  if (1) begin : gen_monitor
    local_dut inner_i(.clk);
    bind inner_i remote_monitor generated_local_i(.clk);
    bind first_i remote_monitor outer_instance_i(.clk);
  end
  bind local_dut remote_monitor type_from_bench_i(.clk);
endmodule
