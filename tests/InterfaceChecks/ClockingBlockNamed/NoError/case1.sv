module m(input logic clk);
  default clocking cb @(posedge clk);
    default input #1step output #0;
  endclocking
endmodule
