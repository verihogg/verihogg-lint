module gate3(input logic a, b, c);
endmodule

module top(input logic a, b, c);
  gate3 open_i((* keep *),,);
  gate3 driven_i((* keep *) a, b, c);
endmodule
