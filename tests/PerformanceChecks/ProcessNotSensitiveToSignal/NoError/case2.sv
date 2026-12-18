module m;
  logic clk, rst_n, d, q;
  always @(posedge clk or negedge rst_n) begin
    if (!rst_n) q <= 0;
    else q <= d;
  end
endmodule
