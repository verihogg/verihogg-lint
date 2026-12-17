module outside_functions(input bit clk);
  integer value;
  function int increment(input int argument);
    return argument + 1;
  endfunction
  task update();
    value <= increment(value);
  endtask
  always @(posedge clk) begin
    value <= value + 1;
  end
  initial value <= 0;
endmodule
