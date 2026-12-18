module port_connections(input logic clk, enable, data_in);
  wire data_out, ready, valid;

  gate3 ordered(enable, data_in, data_out), partial(enable,,);
  gate3 named(.enable, .data_in(data_in), .data_out());
  gate3 wildcard_i(.*);
  gate3 empty(), disconnected(,,);
  mux4 mux_i(enable, data_in, valid, data_out);
  buffer2 buffer_i(data_in, ready);

  bus3 bus_i(clk, ready, valid);
  monitor3 monitor_i(clk, ready, valid);
  bus3 named_bus(.clk, .ready(), .valid(valid));
  monitor3 wildcard_monitor(.*);
endmodule
