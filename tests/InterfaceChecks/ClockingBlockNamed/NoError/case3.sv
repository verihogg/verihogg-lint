module m(input logic clk);
  logic req, ack;

  clocking cb @(posedge clk);
    default input #1step output #0;
    input req;
    output ack;
  endclocking
endmodule
