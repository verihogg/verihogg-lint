interface intf(input logic clk);
  clocking @(posedge clk);
    default input #1step output #0;
  endclocking

  clocking @(negedge clk);
    default input #1step output #0;
  endclocking
endinterface
