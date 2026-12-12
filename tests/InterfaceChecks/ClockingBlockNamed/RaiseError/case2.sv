interface intf(input logic clk);
  clocking cb_named @(posedge clk);
    default input #1step output #0;
  endclocking

  clocking @(negedge clk);
    default input #1step output #0;
  endclocking
endinterface
