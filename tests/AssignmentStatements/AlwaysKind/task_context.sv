module task_context(input bit clk, input int d);
  int task_value, inline_value;
  task update(input int next_value);
    task_value = next_value;
  endtask
  always_ff @(posedge clk) begin
    update(d);
    inline_value = d; // expect-error at columns 5: Only this assignment belongs to always_ff.
  end
endmodule
