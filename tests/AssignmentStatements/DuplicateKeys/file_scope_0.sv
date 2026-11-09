module file_scope_0;
  localparam int INDEX = 0;
  int values[2];
  initial values = '{INDEX: 10, 1: 20, default: 0};
endmodule
