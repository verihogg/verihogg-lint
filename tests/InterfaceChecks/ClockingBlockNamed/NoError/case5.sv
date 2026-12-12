interface intf(input logic clk);
  clocking cb @(posedge clk);
    default input #1step output #0;
  endclocking : cb
endinterface
