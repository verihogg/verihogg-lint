module legacy_bus(clk, enable, {lo, hi});
  input wire clk, enable, lo, hi;
endmodule

module named_bus(clk, enable, .bus({lo, hi}));
  input wire clk, enable, lo, hi;
endmodule

module top(input wire clk, enable, input wire [1:0] data);
  legacy_bus unnamed_port_i(clk, enable, data);
  named_bus named_port_i(clk, enable, data);
endmodule
