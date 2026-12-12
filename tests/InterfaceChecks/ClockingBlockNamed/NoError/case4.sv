module m(input logic clk, input logic rst_n, input logic enable);
  clocking cb @(posedge clk or negedge rst_n);
    default input #1step output #0;
  endclocking
endmodule
