interface intf(input logic clk);
  clocking cb1 @(posedge clk);
    default input #1step output #0;
  endclocking

  clocking cb2 @(negedge clk);
    default input #1step output #0;
  endclocking
endinterface
