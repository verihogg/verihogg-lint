module file_scope_1;
  localparam int INDEX = 1;
  int values[2];
  initial values = '{INDEX: 10, 1: 20, default: 0};
endmodule
