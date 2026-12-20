module counter(input logic clk, output logic count);
  always_ff @(posedge clk) count <= ~count;
endmodule

module passthrough(input logic data, output logic result);
  assign result = data;
endmodule

extern module counter(input logic clk, output logic count);
