module m(input logic clk, input logic rst_n);
  clocking @(posedge clk or negedge rst_n);
    default input #1step output #0;
  endclocking
endmodule
